#include"Object3d.hlsli"

Texture2D<float4> gTexture : register(t0);
Texture2D<float4> gEnvironmentMap : register(t1); // 環境マップ(空の画像)
SamplerState gSampler : register(s0);

static const float kPi = 3.14159265f; // 円周率(環境マッピングで、向き → 画像の位置に直すのに使う)

struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

struct Material
{
    float4 color;
    int lightingMode;
    float3 specularColor;
    float shininess;
    float reflectivity; // 環境マッピング(空の映り込み)の強さ。C++側のMaterialDataと並びを合わせる
    float2 padding;
    float4x4 uvTransform;
};
 
struct DirectionalLight
{
    float4 color;
    float3 direction;
    float intensity;
    float padding2;
};

struct CameraForPS
{
    float3 worldPosition;
    float padding;
};

// インスタンス(同じモデルの1個1個)ぶんのMaterialを、配列にして受け取る
struct MaterialArray
{
    Material items[MAX_INSTANCE];
};
ConstantBuffer<MaterialArray> gMaterials : register(b0);
  
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b1);

ConstantBuffer<CameraForPS> gCamera : register(b2);

PixelShaderOutput main(VertexShaderOutput input)
{
    // 自分の番号のMaterialを、配列から取り出す(VSから渡されたinstanceIdを使う)
    Material material = gMaterials.items[input.instanceId];

    // Textureをサンプリング
    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), material.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    
    // textureのα値が0.0以下のときにPixelを棄却
    if (textureColor.a <= 0.0f)
    {
        discard;
    }
    
    PixelShaderOutput output;
    
    float3 baseColor = material.color.rgb * textureColor.rgb;
    float baseα = material.color.a * textureColor.a;

    if (material.lightingMode == 0)
    {
        // Lightingなし
        output.color.rgb = baseColor;
        output.color.a = baseα;
    }
    else
    {
        // ───────── 拡散反射(Diffuse):面が「どれだけ光を受けているか」 ─────────
        //  ・normal : この面が向いている方向(補間で長さが崩れるので、正規化し直す)
        //  ・NdotL  : 法線と「光源へ向かう向き(-direction)」の内積(cosθ)
        //             1に近い=光が正面から当たる / 0=真横 / 負=裏側
        //  ・direction は「光が進む向き」なので、符号を反転して使う
        float3 normal = normalize(input.normal);
        float NdotL = dot(normal, -gDirectionalLight.direction);
        float intensity = 1.0f;
        
        if (material.lightingMode == 1)
        {
            // Lambert:負の値(裏側)は0に切る → 裏側は真っ暗になる
            intensity = saturate(NdotL);
        }
        else if (material.lightingMode == 2)
        { // Lightingする場合
            //  ・裏側でも真っ暗にならず、陰影がやわらかくなる
            intensity = saturate(NdotL * 0.5f + 0.5f);
            intensity *= intensity;
        }
        
        
        // ───────── 鏡面反射(Specular / Blinn-Phong):ツヤ(ハイライト) ─────────
        //  ・見る位置によって、光って見える場所が変わる(拡散反射との違い)
        //  ・toEye      : このピクセルからカメラへ向かう向き
        //                 (カメラのワールド座標 - ピクセルのワールド座標)
        //  ・halfVector : 「光源へ向かう向き」と「カメラへ向かう向き」の真ん中の向き
        //  ・NdotH      : 法線とhalfVectorの内積
        //                 1に近い=ちょうど光がカメラへ反射している(ハイライトの中心)
        //  ・specularPow: NdotH を shininess 乗してハイライトを絞った値(0〜1)
        //                 shininess が大きい=小さく鋭い / 小さい=広くぼんやり
        float3 toEye = normalize(gCamera.worldPosition - input.worldPosition);
        float3 halfVector = normalize(-gDirectionalLight.direction + toEye);
        float NdotH = dot(normal, halfVector);
        float specularPow = pow(saturate(NdotH), material.shininess);

        // 拡散反射の色
        //  = 基本色(Material色 × テクスチャ) × ライトの色 × 明るさ(intensity) × ライトの強さ
        float3 diffuse =
            baseColor.rgb * gDirectionalLight.color.rgb * intensity * gDirectionalLight.intensity;

        // 鏡面反射の色
        //  = ライトの色 × ライトの強さ × specularPow × 鏡面反射色(specularColor)
        //  ・基本色を掛けないので、ハイライトは光の色そのままになる(金属感を抑えた簡易版)
        float3 specular =
            gDirectionalLight.color.rgb * gDirectionalLight.intensity * specularPow * material.specularColor;

        // 最終的な色 = 拡散反射 + 鏡面反射(アルファは基本色のα)
        output.color.rgb = float3(diffuse + specular);
        output.color.a = baseα;

    }

    // ───────── 環境マッピング:空の画像を映す ─────────
    //  ・reflectivity が 0 のモデルは、この中を通らない(今までと完全に同じ)
    //  ・Lightingの種類(None/Lambert/HalfLambert)に関わらず、最後に混ぜる
    if (material.reflectivity > 0.0f)
    {
        float3 envNormal = normalize(input.normal);
        float3 envToEye = normalize(gCamera.worldPosition - input.worldPosition);

        // 反射の向き(カメラから来た視線が、面で跳ね返る向き)
        float3 r = reflect(-envToEye, envNormal);

        // 向き → 画像の位置(Skysphereの貼り方の逆。経度=atan2、緯度=asin)
        float u = atan2(r.z, r.x) / (2.0f * kPi); // -0.5〜0.5
        if (u < 0.0f)
        {
            u += 1.0f; // 0〜1に直す
        }
        float v = 0.5f - asin(clamp(r.y, -1.0f, 1.0f)) / kPi; // 真上=0、真下=1

        // ifの中なので、Sampleではなく、ミップを指定して読むSampleLevelを使う(ミップは0固定)
        float3 envColor = gEnvironmentMap.SampleLevel(gSampler, float2(u, v), 0).rgb;

        // フレネル(Schlickの近似): 見る角度で、反射の強さが変わる
        //  ・cosTheta : 面の向きとカメラへの向きの内積。1=正面から見ている / 0=真横(ふち)
        //  ・f0       : 正面から見たときの反射の強さ(reflectivityをそのまま使う)
        //  ・fresnel  : 正面ではf0、ふちに近づくほど1(完全な鏡)に近づく
        float cosTheta = saturate(dot(envNormal, envToEye));
        float f0 = saturate(material.reflectivity);
        float fresnel = f0 + (1.0f - f0) * pow(1.0f - cosTheta, 5.0f);

        // 今の色(拡散+鏡面)と、空の色を、fresnelの割合で混ぜる
        output.color.rgb = lerp(output.color.rgb, envColor, fresnel);
    }

    return output;
}
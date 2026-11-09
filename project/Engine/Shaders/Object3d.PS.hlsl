#include"Object3d.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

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
    float3 padding;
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
    
    // textureのα値が0.5以下のときにPixelを棄却
    if (textureColor.a <= 0.5f)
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
    
  
    return output;
}
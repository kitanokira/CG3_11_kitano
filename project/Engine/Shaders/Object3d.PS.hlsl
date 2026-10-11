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
        float3 normal = normalize(input.normal);
        float NdotL = dot(normal, -gDirectionalLight.direction);
        float intensity = 1.0f;
        
        if (material.lightingMode == 1)
        {
            intensity = saturate(NdotL);
        }
        else if (material.lightingMode == 2)
        { // Lightingする場合
        //float cos = saturate(dot(normalize(input.normal), -gDirectionalLight.direction)); 元の処理あえて残してる
            intensity = saturate(NdotL * 0.5f + 0.5f);
            intensity *= intensity;
        }
        
        
        // ── Specular(Blinn-Phong) ──
        float3 toEye = normalize(gCamera.worldPosition - input.worldPosition);
        float3 halfVector = normalize(-gDirectionalLight.direction + toEye);
        float NdotH = dot(normal, halfVector);
        float specularPow = pow(saturate(NdotH), material.shininess);

        float3 diffuse =
            baseColor.rgb * gDirectionalLight.color.rgb * intensity * gDirectionalLight.intensity;

        // Specularは基本色に依らず光の色をそのまま反射させる(金属感を抑えた簡易版)
        float3 specular =
            gDirectionalLight.color.rgb * gDirectionalLight.intensity * specularPow * material.specularColor;

        output.color.rgb = float3(diffuse + specular);
        output.color.a = baseα;
      
    }
    
  
    return output;
}
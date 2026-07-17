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
    int lightingMode; // 0:なし 1:Lambert 2:HalfLambert
    float shininess; // ← 追加: Specularの鋭さ(累乗値)
    float2 padding; // 16byteアライメント調整用に変更
    float4x4 uvTransform;
};
 
struct DirectionalLight
{
    float4 color;
    float3 direction;
    float intensity;
    float3 cameraWorldPosition;
    float padding2;
};

ConstantBuffer<Material> gMaterial : register(b0);
  
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b1);

PixelShaderOutput main(VertexShaderOutput input)
{
    // Textureをサンプリング
    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    
    PixelShaderOutput output;
    
    float4 baseColor = gMaterial.color * textureColor;
    
    if (gMaterial.lightingMode == 0)
    {
        // Lightingなし
        output.color = baseColor;
    }
    else
    {
        float3 normal = normalize(input.normal);
        float NdotL = dot(normal, -gDirectionalLight.direction);
        float intensity = 1.0f;
        
        if (gMaterial.lightingMode == 1)
        {
            intensity = saturate(NdotL);
        }
        else if (gMaterial.lightingMode == 2)
        { // Lightingする場合
        //float cos = saturate(dot(normalize(input.normal), -gDirectionalLight.direction)); 元の処理あえて残してる
            intensity = saturate(NdotL * 0.5f + 0.5f);
            intensity *= intensity;
        }
        
        
        // ── Specular(Blinn-Phong) ──
        float3 toEye = normalize(gDirectionalLight.cameraWorldPosition - input.worldPosition);
        float3 halfVector = normalize(-gDirectionalLight.direction + toEye);
        float NdotH = dot(normal, halfVector);
        float specularPow = pow(saturate(NdotH), gMaterial.shininess);

        float3 diffuse =
            baseColor.rgb * gDirectionalLight.color.rgb * intensity * gDirectionalLight.intensity;

        // Specularは基本色に依らず光の色をそのまま反射させる(金属感を抑えた簡易版)
        float3 specular =
            gDirectionalLight.color.rgb * gDirectionalLight.intensity * specularPow;

        output.color = float4(diffuse + specular, baseColor.a);
    }
    
  
    return output;
}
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
    float3 padding;
    float4x4 uvTransform;
};
 
struct DirectionalLight
{
    float4 color;
    float3 direction;
    float intensity;
};

ConstantBuffer<Material> gMaterial : register(b0);
  
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b1);

PixelShaderOutput main(VertexShaderOutput input)
{
    // Textureをサンプリング
    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    
    PixelShaderOutput output;
    
    if (gMaterial.lightingMode == 0)
    {
        // Lightingなし
        output.color = gMaterial.color * textureColor;
    }
    else
    {
        if (gMaterial.lightingMode == 1)
        {
            float cos = saturate(dot(normalize(input.normal), -gDirectionalLight.direction));
            output.color = gMaterial.color * textureColor * gDirectionalLight.color * cos * gDirectionalLight.intensity;
        }
        else if (gMaterial.lightingMode == 2)
        { // Lightingする場合
        //float cos = saturate(dot(normalize(input.normal), -gDirectionalLight.direction)); 元の処理あえて残してる
            float NdotL = dot(normalize(input.normal), -gDirectionalLight.direction); //法線とライト方向の内積
            float cos = pow(NdotL * 0.5f + 0.5f, 2.0f);
            output.color = gMaterial.color * textureColor * gDirectionalLight.color * cos * gDirectionalLight.intensity;
        }
    }
    
  
    return output;
}
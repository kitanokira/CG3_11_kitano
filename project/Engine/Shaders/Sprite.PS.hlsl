struct Material
{
    float4 color;
    int enableLighting;
    float3 specularColor;
    float shininess;
    float3 padding;
    float4x4 uvTransform;
};
ConstantBuffer<Material> gMaterial : register(b0);

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    float4 transformedUV = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);

    PixelShaderOutput output;
    float3 baseColor = gMaterial.color.rgb * textureColor.rgb;
    float baseAlpha = gMaterial.color.a * textureColor.a;

    if (baseAlpha <= 0.0f)
    {
        discard;
    }
    
    output.color.rgb = baseColor;
    output.color.a = baseAlpha; // ライティング計算なし
    return output;
}
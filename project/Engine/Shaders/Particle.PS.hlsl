#include "Particle.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    float4 textureColor = gTexture.Sample(gSampler, input.texcoord);

    PixelShaderOutput output;
    output.color.rgb = input.color.rgb * textureColor.rgb; // 粒の色 × テクスチャ(ライティングなし)
    output.color.a = input.color.a * textureColor.a;

    // 完全に透明なら、描かない
    if (output.color.a == 0.0f)
    {
        discard;
    }
    return output;
}
#include "Sky.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

static const float kHalfPi = 1.57079632679f;
static const float kRepeatU = 1.0f; // 横に、画像を何回繰り返すか(見た目を見て調整する)

float4 main(VSOutput input) : SV_TARGET0
{
    return gTexture.Sample(gSampler, input.texcoord);
}

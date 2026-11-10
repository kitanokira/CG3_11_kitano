#include "Water.hlsli"

Texture2D<float4> gEnvironmentMap : register(t0); // 環境マップ(空の画像)
Texture2D<float4> gNormalMap : register(t1);      // 法線マップ(波の模様。数値の画像)
SamplerState gSampler : register(s0);

static const float kPi = 3.14159265f; // 円周率(向き → 画像の位置に直すのに使う)

struct WaterData // b0 (PS)。C++側のWater::WaterDataと並びを合わせる
{
    float4 color;
    float reflectivity;
    float normalStrength; // 波の強さ
    float tiling;         // 1ワールド単位あたりのタイル数
    float time;           // 経過秒
    float flowSpeed;      // 流れる速さ
    float3 padding;
};
ConstantBuffer<WaterData> gWater : register(b0);

struct CameraForPS // b1 (PS)
{
    float3 worldPosition;
    float padding;
};
ConstantBuffer<CameraForPS> gCamera : register(b1);

float4 main(VSOutput input) : SV_TARGET0
{
    // 法線マップから傾きを読む(ワールドのXZを、そのままUVにする = 真上から投影)
    //  ・拡大しても、波の大きさが変わらない / 水平に近い面向き
    //  ・向きと細かさが違う2回を重ねて、単調な繰り返しを目立たなくする
    float2 uv = input.worldPosition.xz * gWater.tiling;
    float flow = gWater.time * gWater.flowSpeed;
    float2 tiltA = gNormalMap.Sample(gSampler, uv + float2(flow, flow * 0.7f)).rg * 2.0f - 1.0f;
    float2 tiltB = gNormalMap.Sample(gSampler, uv * 1.7f + float2(-flow * 0.8f, flow * 0.5f)).rg * 2.0f - 1.0f;
    float2 tilt = (tiltA + tiltB) * 0.5f;

    // 板の法線に、傾きを足して、揺れた法線にする(0〜1の画像の値を -1〜1 に直してある)
    float3 normal = normalize(normalize(input.normal) + float3(tilt.x, 0.0f, tilt.y) * gWater.normalStrength);
    float3 toEye = normalize(gCamera.worldPosition - input.worldPosition);

    // 反射の向き(カメラから来た視線が、水面で跳ね返る向き)
    float3 r = reflect(-toEye, normal);

    // 向き → 空の画像の位置(Object3d.PS.hlslの環境マッピングと同じ。経度=atan2、緯度=asin)
    float u = atan2(r.z, r.x) / (2.0f * kPi); // -0.5〜0.5
    if (u < 0.0f)
    {
        u += 1.0f; // 0〜1に直す
    }
    // 真上=0、真下=1。サンプラーが縦もWRAPなので、両極で反対側の端の色が混ざらないよう、端を避ける
    float v = clamp(0.5f - asin(clamp(r.y, -1.0f, 1.0f)) / kPi, 0.001f, 0.999f);
    float3 skyColor = gEnvironmentMap.SampleLevel(gSampler, float2(u, v), 0).rgb;

    // フレネル(Schlickの近似): 正面ではf0、ふち(浅い角度)ほど1(鏡)に近づく
    float cosTheta = saturate(dot(normal, toEye));
    float f0 = saturate(gWater.reflectivity);
    float fresnel = f0 + (1.0f - f0) * pow(1.0f - cosTheta, 5.0f);

    // 水の色と、空の色を、fresnelの割合で混ぜる
    float3 color = lerp(gWater.color.rgb, skyColor, fresnel);
    return float4(color, gWater.color.a);
}

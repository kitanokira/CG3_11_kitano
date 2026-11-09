#include "Sky.hlsli"

struct CameraMatrix
{
    float4x4 view;
    float4x4 projection;
};
ConstantBuffer<CameraMatrix> gCamera : register(b0); // Camera の定数バッファを、そのまま使う

struct VSInput
{
    float3 position : POSITION0;
    float2 texcoord : TEXCOORD0;
};

VSOutput main(VSInput input)
{
    VSOutput output;

    // w=0 にすると、ビュー行列の「移動」が掛からない(向きだけ反映される) = 空はカメラについてくる
    float4 viewPos = mul(float4(input.position, 0.0f), gCamera.view);
    float4 clipPos = mul(float4(viewPos.xyz, 1.0f), gCamera.projection);

    // z を w にすると、w で割った後の深度が必ず 1.0(一番奥)になる
    output.position = clipPos.xyww;

    output.texcoord = input.texcoord;
    output.direction = input.position;
    return output;
}

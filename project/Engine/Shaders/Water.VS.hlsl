#include "Water.hlsli"

struct TransformationMatrix // b0 (VS) - WorldTransform由来
{
    float4x4 World;
    float4x4 worldInverseTranspose;
};
ConstantBuffer<TransformationMatrix> gTransform : register(b0);

struct CameraMatrix // b1 (VS) - Camera由来
{
    float4x4 view;
    float4x4 projection;
};
ConstantBuffer<CameraMatrix> gCamera : register(b1);

struct VSInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

VSOutput main(VSInput input)
{
    VSOutput output;

    float4x4 worldViewProjection = mul(gTransform.World, mul(gCamera.view, gCamera.projection));
    output.position = mul(input.position, worldViewProjection);
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, (float3x3) gTransform.worldInverseTranspose));

    // ワールド座標を計算してPSへ渡す(カメラへの向きを求めるのに使う)
    output.worldPosition = mul(input.position, gTransform.World).xyz;

    // 反射カメラの画面で、この点がどこに写るか(PSが、反射の画像の読む位置に直す)
    // 頂点ごとに求める。GPUが、遠近を正しく補間してくれる(ピクセルごとに行列を掛けるより軽い)
    output.reflectionPosition = mul(float4(output.worldPosition, 1.0f), gWater.reflectionViewProjection);
    return output;
}

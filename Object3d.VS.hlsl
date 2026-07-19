#include "Object3d.hlsli"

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

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};


VertexShaderOutput main(VertexShaderInput input)
{
    VertexShaderOutput output;
    float4x4 worldViewProjection = mul(gTransform.World, mul(gCamera.view, gCamera.projection));
    output.position = mul(input.position, worldViewProjection);
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, (float3x3) gTransform.worldInverseTranspose));

     // ワールド座標を計算してPSへ渡す
    output.worldPosition = mul(input.position, gTransform.World).xyz;
    
    return output;
}
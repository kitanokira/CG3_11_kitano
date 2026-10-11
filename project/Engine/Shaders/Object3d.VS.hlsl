#include "Object3d.hlsli"

struct TransformationMatrix // b0 (VS) - WorldTransform由来
{
    float4x4 World;
    float4x4 worldInverseTranspose;
};
// インスタンス(同じモデルの1個1個)ぶんの行列を、配列にして受け取る
struct TransformArray
{
    TransformationMatrix items[MAX_INSTANCE];
};
ConstantBuffer<TransformArray> gTransforms : register(b0);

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


// SV_InstanceID = 「今、何番目のインスタンスを描いているか」(0から始まる番号)をGPUが自動で入れてくれる
VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    // 自分の番号の行列を、配列から取り出す(今は1個しか描かないので、常に0番)
    TransformationMatrix transform = gTransforms.items[instanceId];

    VertexShaderOutput output;
    float4x4 worldViewProjection = mul(transform.World, mul(gCamera.view, gCamera.projection));
    output.position = mul(input.position, worldViewProjection);
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, (float3x3) transform.worldInverseTranspose));

     // ワールド座標を計算してPSへ渡す
    output.worldPosition = mul(input.position, transform.World).xyz;

    // PSがMaterialを選べるように、番号も渡す
    output.instanceId = instanceId;

    return output;
}
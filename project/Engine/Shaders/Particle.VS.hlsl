#include "Particle.hlsli"

// 粒1個ぶんのデータ。C++側の ParticleForGPU と、並びと大きさ(80バイト)を必ず合わせる
struct ParticleForGPU
{
    float4x4 world;
    float4 color;
};

// ConstantBuffer の配列(256個まで)ではなく、StructuredBuffer(SRV)で受け取る
//   SRV なので、レジスタは b ではなく t を使う
StructuredBuffer<ParticleForGPU> gParticles : register(t0);

struct CameraMatrix
{
    float4x4 view;
    float4x4 projection;
};
ConstantBuffer<CameraMatrix> gCamera : register(b0);

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0; // 使わないが、頂点のレイアウト(VertexData)に合わせて宣言しておく
};

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    // 自分の番号の粒を、配列と同じようにインデックスで取り出す
    ParticleForGPU particle = gParticles[instanceId];

    VertexShaderOutput output;
    // Object3d.VS.hlsl と同じ掛け順(world → view → projection)
    float4x4 worldViewProjection = mul(particle.world, mul(gCamera.view, gCamera.projection));
    output.position = mul(input.position, worldViewProjection);
    output.texcoord = input.texcoord;
    output.color = particle.color;
    return output;
}
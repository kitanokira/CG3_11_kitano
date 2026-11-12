#include "Particle.hlsli"

// 粒1個ぶんのデータ。C++側の ParticleForGPU と、並びと大きさ(96バイト)を必ず合わせる
struct ParticleForGPU
{
    float4x4 world;
    float4 color;
    uint useBillboard; // 1なら、描くカメラのほうへ板を向ける(world には、拡大・Z回転・移動だけが入っている)
    float3 padding;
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
    if (particle.useBillboard != 0)
    {
        // ビルボード: 描くカメラのほうへ、板を向ける
        // ① 粒の中心を、カメラから見た座標(ビュー空間。右が+x、上が+y)へ移す(world の4行目が、中心の位置)
        float4 center = mul(float4(particle.world[3].xyz, 1.0f), gCamera.view);
        // ② 板の頂点を、拡大・Z回転だけ反映した位置にする(world の左上3x3は、拡大とZ回転だけ)
        float3 offset = mul(input.position.xyz, (float3x3) particle.world);
        // ③ ビュー空間で、中心に足す(x,y 方向にだけ広がるので、板は、必ず画面と平行になる) → 画面の位置へ
        output.position = mul(float4(center.xyz + offset, 1.0f), gCamera.projection);
    }
    else
    {
        // Object3d.VS.hlsl と同じ掛け順(world → view → projection)
        float4x4 worldViewProjection = mul(particle.world, mul(gCamera.view, gCamera.projection));
        output.position = mul(input.position, worldViewProjection);
    }
    output.texcoord = input.texcoord;
    output.color = particle.color;
    return output;
}
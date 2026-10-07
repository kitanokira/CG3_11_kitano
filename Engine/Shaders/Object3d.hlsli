// Object3d.hlsli

// 1回の描画(DrawInstanced)でまとめて描ける最大数
// ConstantBufferの配列の大きさになる。C++側(バッチ処理)でも同じ値を使うこと
#define MAX_INSTANCE 256

struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float3 worldPosition : POSITION0;
    // 何番目のインスタンスか(PSで自分のMaterialを選ぶために、VSから渡す)
    // nointerpolation = 整数なので、ピクセルごとの補間をしない
    nointerpolation uint instanceId : TEXCOORD1;
};
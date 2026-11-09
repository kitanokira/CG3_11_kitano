// 空(Skysphere)用の、VertexShaderからPixelShaderへ渡すデータ
struct VSOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 direction : TEXCOORD1; // 球の中心から見た向き(ピクセルの高さを知るのに使う)
};

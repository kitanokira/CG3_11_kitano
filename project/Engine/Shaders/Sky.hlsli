// 空(Skysphere)用の、VertexShaderからPixelShaderへ渡すデータ
struct VSOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};

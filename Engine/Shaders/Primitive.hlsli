#pragma pack_matrix(row_major)

cbuffer ViewProjection : register(b0)
{
    matrix view;
    matrix projection;
};

struct VSOutput
{
    float4 svpos : SV_POSITION;
    float4 color : COLOR;
};
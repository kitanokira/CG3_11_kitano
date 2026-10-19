// Particle.hlsli

// VS → PS に渡すデータ
struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float4 color : COLOR0; // 粒ごとの色(アルファ含む)。VSが StructuredBuffer から読んで渡す
};
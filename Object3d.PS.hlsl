struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

struct Material
{
    float4 color;
};
  
ConstantBuffer<Material> gMatrial : register(b0);
  
PixelShaderOutput main()
{
    PixelShaderOutput output;
    output.color = gMatrial.color;
    return output;
}
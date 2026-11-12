// 水(Water)用の、VertexShader と PixelShader で共有するもの

// 水の設定(b2。VS と PS の両方が読む)。C++側のWater::WaterDataと、並びと大きさ(112バイト)を必ず合わせる
struct WaterData
{
    float4 color;
    float reflectivity;
    float normalStrength; // 波の強さ
    float tiling;         // 1ワールド単位あたりのタイル数
    float time;           // 経過秒
    float flowSpeed;      // 流れる速さ
    uint useReflection;   // 1なら反射の画像(平面反射)、0なら空の画像(環境マップ)を映す
    float reflectionDistortion; // 反射の画像を、波の傾きでずらして読む量
    float padding;
    float4x4 reflectionViewProjection; // 反射カメラの View × Projection(VS が、反射の画像の読む位置を求めるのに使う)
};
ConstantBuffer<WaterData> gWater : register(b2);

// VertexShaderからPixelShaderへ渡すデータ
struct VSOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float3 worldPosition : POSITION0;
    float4 reflectionPosition : TEXCOORD1; // 反射カメラから見た、この点の位置(同次座標。PSで w で割る)
};

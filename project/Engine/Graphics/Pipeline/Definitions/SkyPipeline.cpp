#include "Graphics/Pipeline/PipelineDefinitions.h"

// Sky: 空(Skysphere)用。Camera(view, projection) と、空の画像だけを使う
PipelineDesc MakeSkyPipelineDesc() {
	PipelineDesc d;
	d.vertexShaderPath = L"Engine/Shaders/Sky.VS.hlsl";
	d.pixelShaderPath = L"Engine/Shaders/Sky.PS.hlsl";

	// POSITION(float3) + TEXCOORD(float2) の2要素のみ。法線は使わない
	d.inputElements.resize(2);
	d.inputElements[0].SemanticName = "POSITION";
	d.inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	d.inputElements[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
	d.inputElements[1].SemanticName = "TEXCOORD";
	d.inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	d.inputElements[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	d.rootSignature
		.AddCBV(0, D3D12_SHADER_VISIBILITY_VERTEX)       // [0] Camera(view, projection) (VS, b0)
		.AddSRVTable(0, D3D12_SHADER_VISIBILITY_PIXEL)   // [1] 空の画像                 (PS, t0)
		// 横は繰り返し(一周つながる)、縦は端で止める(上端と下端の色が混ざらないように)
		.UseLinearSampler(0, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP);

	d.cullMode = D3D12_CULL_MODE_NONE;                   // 内側から見るので、面の向きは気にしない
	d.depthTest = true;                                  // 深度テストはする(深度は1.0なので、何も描いていない所にだけ出る)
	d.depthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;      // 深度は書き込まない
	d.blendSwitchable = false;                           // ブレンドなし(None)だけ
	return d;
}

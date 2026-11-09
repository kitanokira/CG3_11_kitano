#include "Graphics/Pipeline/PipelineDefinitions.h"

// Sprite: Material, WVP, Texture
PipelineDesc MakeSpritePipelineDesc() {
	PipelineDesc d;
	d.vertexShaderPath = L"Engine/Shaders/Sprite.VS.hlsl";
	d.pixelShaderPath = L"Engine/Shaders/Sprite.PS.hlsl";
	d.inputElements = VertexDataInputElements();

	d.rootSignature
		.AddCBV(0, D3D12_SHADER_VISIBILITY_PIXEL)        // [0] Material (PS, b0)
		.AddCBV(0, D3D12_SHADER_VISIBILITY_VERTEX)       // [1] WVP      (VS, b0)
		.AddSRVTable(0, D3D12_SHADER_VISIBILITY_PIXEL)   // [2] Texture  (PS, t0)
		.UseLinearWrapSampler(0);                        // 静的サンプラー s0

	d.cullMode = D3D12_CULL_MODE_BACK;                   // 裏面(時計周り)を表示しない
	d.depthTest = false;                                 // 2Dは深度を使わない(描いた順で重ねる)
	d.depthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;      // Depth値は書き込まない
	return d;
}

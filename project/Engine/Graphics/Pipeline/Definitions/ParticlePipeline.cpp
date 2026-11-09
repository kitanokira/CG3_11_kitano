#include "Graphics/Pipeline/PipelineDefinitions.h"

// Particle: StructuredBufferのインスタンシング
PipelineDesc MakeParticlePipelineDesc() {
	PipelineDesc d;
	d.vertexShaderPath = L"Engine/Shaders/Particle.VS.hlsl";
	d.pixelShaderPath = L"Engine/Shaders/Particle.PS.hlsl";
	d.inputElements = VertexDataInputElements();         // 板ポリの頂点は VertexData(Object3Dと同じ)

	d.rootSignature
		.AddSRVTable(0, D3D12_SHADER_VISIBILITY_VERTEX)  // [0] 粒の配列(StructuredBuffer) (VS, t0)
		.AddCBV(0, D3D12_SHADER_VISIBILITY_VERTEX)       // [1] Camera                      (VS, b0)
		.AddSRVTable(0, D3D12_SHADER_VISIBILITY_PIXEL)   // [2] Texture                     (PS, t0)
		.UseLinearWrapSampler(0);                        // 静的サンプラー s0

	// (移す前のコメントは「裏からも見えるようにする」だったが、設定は BACK(裏面を消す)。挙動は変えずに、そのまま移した)
	d.cullMode = D3D12_CULL_MODE_BACK;
	d.depthTest = true;                                  // 深度テストはする(不透明なものの奥では、隠れる)
	d.depthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;      // 深度は書き込まない(粒どうしが、お互いを消さないように)
	return d;
}

#include "Graphics/Pipeline/PipelineDefinitions.h"

// Object3D: Triangle / Sphere / ObjModel 共通
// (Material, WorldTransform, Camera, Texture, DirectionalLight, CameraForPS, 環境マップ)
PipelineDesc MakeObject3DPipelineDesc() {
	PipelineDesc d;
	d.vertexShaderPath = L"Engine/Shaders/Object3d.VS.hlsl";
	d.pixelShaderPath = L"Engine/Shaders/Object3d.PS.hlsl";
	d.inputElements = VertexDataInputElements();

	// 足した順番が、ルートパラメーターの番号(SetGraphicsRoot〜の第1引数)になる
	d.rootSignature
		.AddCBV(0, D3D12_SHADER_VISIBILITY_PIXEL)        // [0] Material配列     (PS, b0)
		.AddCBV(0, D3D12_SHADER_VISIBILITY_VERTEX)       // [1] 行列配列         (VS, b0)
		.AddCBV(1, D3D12_SHADER_VISIBILITY_VERTEX)       // [2] Camera           (VS, b1)
		.AddSRVTable(0, D3D12_SHADER_VISIBILITY_PIXEL)   // [3] Texture          (PS, t0)
		.AddCBV(1, D3D12_SHADER_VISIBILITY_PIXEL)        // [4] DirectionalLight (PS, b1)
		.AddCBV(2, D3D12_SHADER_VISIBILITY_PIXEL)        // [5] CameraForPS      (PS, b2)
		.AddSRVTable(1, D3D12_SHADER_VISIBILITY_PIXEL)   // [6] 環境マップ       (PS, t1)
		.UseLinearWrapSampler(0);                        // 静的サンプラー s0

	d.cullMode = D3D12_CULL_MODE_BACK;                   // 裏面(時計周り)を表示しない
	d.depthTest = true;
	d.depthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;       // 深度を書き込む
	d.makeNoDepthWriteVariant = true;                    // 半透明用に、深度を書かない版も作る
	return d;
}

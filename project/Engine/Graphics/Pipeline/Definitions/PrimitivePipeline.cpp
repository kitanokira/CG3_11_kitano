#include "Graphics/Pipeline/PipelineDefinitions.h"

// Primitive: 線分など(デバッグ表示)
PipelineDesc MakePrimitivePipelineDesc() {
	PipelineDesc d;
	d.vertexShaderPath = L"Engine/Shaders/PrimitiveVS.hlsl";
	d.pixelShaderPath = L"Engine/Shaders/PrimitivePS.hlsl";

	// POSITION(float3) + COLOR(float4) の2要素のみ。Object3Dと違いTEXCOORD/NORMALは不要
	d.inputElements.resize(2);
	d.inputElements[0].SemanticName = "POSITION";
	d.inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	d.inputElements[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
	d.inputElements[1].SemanticName = "COLOR";
	d.inputElements[1].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	d.inputElements[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	// テクスチャもサンプラーも使わない(UseLinearWrapSampler を呼ばない)
	d.rootSignature
		.AddCBV(0, D3D12_SHADER_VISIBILITY_VERTEX);      // [0] ViewProjection (VS, b0)

	d.topology = D3D_PRIMITIVE_TOPOLOGY_LINELIST;        // 三角形ではなく線分
	d.cullMode = D3D12_CULL_MODE_NONE;                   // 線には裏表の概念がないためカリングしない
	d.depthTest = true;                                  // Depthテストは有効(奥のオブジェクトに隠れさせたい)
	d.depthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;      // Depth値は書き込まない(線が他の描画のZを汚さないように)
	d.blendSwitchable = false;                           // ブレンドなし(None)だけ
	return d;
}

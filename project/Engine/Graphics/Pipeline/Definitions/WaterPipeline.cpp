#include "Graphics/Pipeline/PipelineDefinitions.h"

// Water: 水用。好きなモデル(VertexData: 位置・UV・法線)を、水のシェーダーで描く
PipelineDesc MakeWaterPipelineDesc() {
	PipelineDesc d;
	d.vertexShaderPath = L"Engine/Shaders/Water.VS.hlsl";
	d.pixelShaderPath = L"Engine/Shaders/Water.PS.hlsl";
	d.inputElements = VertexDataInputElements();   // ObjModelのメッシュと同じ並び

	// 足した順番が、ルートパラメーターの番号(SetGraphicsRoot〜の第1引数)になる
	d.rootSignature
		.AddCBV(0, D3D12_SHADER_VISIBILITY_VERTEX)       // [0] WorldTransform (VS, b0)
		.AddCBV(1, D3D12_SHADER_VISIBILITY_VERTEX)       // [1] Camera         (VS, b1)
		.AddCBV(2, D3D12_SHADER_VISIBILITY_ALL)          // [2] WaterData      (VS+PS, b2) VS が反射の位置を求めるので ALL。b0 は VS の WorldTransform と重なるので b2
		.AddCBV(1, D3D12_SHADER_VISIBILITY_PIXEL)        // [3] CameraForPS    (PS, b1)
		.AddSRVTable(0, D3D12_SHADER_VISIBILITY_PIXEL)   // [4] 空の画像       (PS, t0)
		.AddSRVTable(1, D3D12_SHADER_VISIBILITY_PIXEL)   // [5] 法線マップ     (PS, t1)
		.AddSRVTable(2, D3D12_SHADER_VISIBILITY_PIXEL)   // [6] 反射の画像     (PS, t2)
		.UseLinearWrapSampler(0);                        // 縦横とも繰り返す(法線マップが、縦にも繰り返すため)

	d.cullMode = D3D12_CULL_MODE_BACK;                   // 裏面(時計周り)を表示しない
	d.depthTest = true;
	d.depthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;       // 深度を書き込む
	d.blendSwitchable = false;                           // ブレンドなし(None)だけ(半透明は、あとの段階で)
	return d;
}

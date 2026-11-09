#pragma once
#include <d3d12.h>
#include <string>
#include <vector>
#include "RootSignatureBuilder.h"

/// <summary>
/// 1つのパイプライン(シェーダー + 描画の設定)の「説明」(注文票)
/// 種類ごとの違いだけを書く。作る処理(工場)は GraphicsPipeline が行う
/// = が付いているメンバーは既定値。書かなければ、その値になる
/// </summary>
struct PipelineDesc {
	// シェーダー(.hlslのパス。実行時にDXCでコンパイルする)
	std::wstring vertexShaderPath;
	std::wstring pixelShaderPath;

	// 頂点の入力(頂点バッファの中身の並び)
	std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;

	// ルートシグネチャ(シェーダーが受け取る資源の並び)
	RootSignatureBuilder rootSignature;

	// 形状。三角形か、線か
	D3D_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

	// 裏面を表示しない設定(BACK=裏面を消す / NONE=両面とも表示)
	D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK;

	// 深度
	bool depthTest = true;                                                   // 深度テストをするか
	D3D12_DEPTH_WRITE_MASK depthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;      // 深度を書き込むか
	D3D12_COMPARISON_FUNC depthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;      // 小さいものを優先して表示する

	// true: ブレンドモードを切り替えられる(全モードぶんのPSOを作る)
	// false: ブレンドなし(None)だけ
	bool blendSwitchable = true;

	// true: 「深度を書き込まない版」のPSOも作る(Object3Dの半透明描画用)
	bool makeNoDepthWriteVariant = false;
};

/// <summary>
/// 頂点データ VertexData(position, texcoord, normal)用の、入力の並び
/// Object3D / Sprite / Particle が、同じ並びを使う
/// </summary>
inline std::vector<D3D12_INPUT_ELEMENT_DESC> VertexDataInputElements() {
	std::vector<D3D12_INPUT_ELEMENT_DESC> e(3);
	e[0].SemanticName = "POSITION";
	e[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	e[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	e[1].SemanticName = "TEXCOORD";
	e[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	e[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	e[2].SemanticName = "NORMAL";
	e[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	e[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
	return e;
}

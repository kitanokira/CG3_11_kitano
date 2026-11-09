#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include "Base/ComPtr.h"
#include "BlendMode.h"
#include "PipelineDesc.h"

/// <summary>
/// 1つのパイプライン = ルートシグネチャ + PSO(ブレンドモードごと)
/// PipelineDesc(説明)から作る「工場」。PipelineManager が、種類ごとに1つずつ持つ
/// </summary>
class GraphicsPipeline {
public:
	/// <summary>
	/// 説明どおりに、ルートシグネチャ・シェーダー・PSOを作る
	/// </summary>
	void Initialize(ID3D12Device* device, const PipelineDesc& desc);

	ID3D12RootSignature* GetRootSignature() const { return rootSignature_.Get(); }

	/// <summary>
	/// 形状(三角形リスト / 線リストなど)。IASetPrimitiveTopology に渡す
	/// </summary>
	D3D_PRIMITIVE_TOPOLOGY GetTopology() const { return topology_; }

	/// <summary>
	/// ブレンドモードを切り替えられるか(falseなら、Noneだけ)
	/// </summary>
	bool IsBlendSwitchable() const { return blendSwitchable_; }

	/// <summary>
	/// 「深度を書き込まない版」のPSOを持っているか
	/// </summary>
	bool HasNoDepthWriteVariant() const { return hasNoDepthWriteVariant_; }

	/// <summary>
	/// ブレンドモードと深度書き込みの設定から、使うPSOを選ぶ
	/// 切り替えられない設定が来たときは、持っているものに丸める(Noneだけの場合は、必ずNone)
	/// </summary>
	ID3D12PipelineState* GetPipelineState(BlendMode blend, bool depthWrite) const;

private:
	// シェーダーに渡す資源の並び(受付表)
	ComPtr<ID3D12RootSignature> rootSignature_;

	// ブレンドモードごとのPSO(添字はBlendModeの値)
	ComPtr<ID3D12PipelineState> pipelineStates_[kCountOfBlendMode];

	// 深度書き込みを無効にしたPSO(makeNoDepthWriteVariantのときだけ作る。Object3Dの半透明描画用)
	ComPtr<ID3D12PipelineState> pipelineStatesNoDepthWrite_[kCountOfBlendMode];

	// コンパイル済みシェーダー(持ち主はここ)
	ComPtr<IDxcBlob> vertexShaderBlob_;
	ComPtr<IDxcBlob> pixelShaderBlob_;

	// Bind が使うので、説明から覚えておく
	D3D_PRIMITIVE_TOPOLOGY topology_ = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
	bool blendSwitchable_ = true;
	bool hasNoDepthWriteVariant_ = false;
};

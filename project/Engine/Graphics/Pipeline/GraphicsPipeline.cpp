#include "GraphicsPipeline.h"
#include "Graphics/DirectXCommon.h"
#include <cassert>

// このファイルの中でしか使えない補助関数
namespace {

// ブレンドモードからBlendStateを作る(PipelineManager::MakeBlendDescを、そのまま移した)
// 新しいブレンドモードを足したいときは、enumとここのcaseを1つ足すだけ
D3D12_BLEND_DESC MakeBlendDesc(BlendMode mode) {
	D3D12_BLEND_DESC desc{};
	auto& rt = desc.RenderTarget[0];

	//すべての色要素を書き込む
	rt.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	//αの設定は全モード共通
	rt.SrcBlendAlpha = D3D12_BLEND_ONE;
	rt.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	rt.DestBlendAlpha = D3D12_BLEND_ZERO;

	//ブレンドなし
	if (mode == kBlendModeNone) {
		rt.BlendEnable = FALSE;
		return desc;
	}
	rt.BlendEnable = TRUE;

	switch (mode) {
	case kBlendModeNormal:   // Src*SrcA + Dest*(1-SrcA)
		rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
		break;
	case kBlendModeAdd:      // Src*SrcA + Dest*1
		rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_ONE;
		break;
	case kBlendModeSubtract: // Dest*1 - Src*SrcA  (REV_SUBTRACT = Dest - Src)
		rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		rt.BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
		rt.DestBlend = D3D12_BLEND_ONE;
		break;
	case kBlendModeMultiply: // Src*0 + Dest*Src
		rt.SrcBlend = D3D12_BLEND_ZERO;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_SRC_COLOR;
		break;
	case kBlendModeScreen:   // Src*(1-Dest) + Dest*1
		rt.SrcBlend = D3D12_BLEND_INV_DEST_COLOR;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_ONE;
		break;
	default:
		break;
	}
	return desc;
}

// 形状(トポロジ)から、PSOに渡す「種類」を決める
// (PSOには大まかな種類、IASetPrimitiveTopologyには細かい形状を渡すので、2種類の指定がある)
D3D12_PRIMITIVE_TOPOLOGY_TYPE ToTopologyType(D3D_PRIMITIVE_TOPOLOGY topology) {
	switch (topology) {
	case D3D_PRIMITIVE_TOPOLOGY_LINELIST:
	case D3D_PRIMITIVE_TOPOLOGY_LINESTRIP:
		return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
	case D3D_PRIMITIVE_TOPOLOGY_POINTLIST:
		return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
	default:
		return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	}
}

} // namespace

void GraphicsPipeline::Initialize(ID3D12Device* device, const PipelineDesc& desc) {
	// ① Bindが後で使う値を、説明から覚える
	topology_ = desc.topology;
	blendSwitchable_ = desc.blendSwitchable;
	hasNoDepthWriteVariant_ = desc.makeNoDepthWriteVariant;

	// ② ルートシグネチャ(PSOを作るのに必要なので、最初に作る)
	rootSignature_ = desc.rootSignature.Build(device);

	// ③ シェーダーのコンパイル
	vertexShaderBlob_ = DirectXCommon::GetInstance()->CompileShader(desc.vertexShaderPath, L"vs_6_0");
	pixelShaderBlob_ = DirectXCommon::GetInstance()->CompileShader(desc.pixelShaderPath, L"ps_6_0");
	assert(vertexShaderBlob_ && pixelShaderBlob_);

	// ④ InputLayout(説明の配列の、先頭アドレスと個数を渡す)
	D3D12_INPUT_LAYOUT_DESC inputLayout{};
	inputLayout.pInputElementDescs = desc.inputElements.data();
	inputLayout.NumElements = static_cast<UINT>(desc.inputElements.size());

	// ⑤ RasterizerState(三角形の中を塗りつぶす)と、DepthStencilState
	D3D12_RASTERIZER_DESC raster{};
	raster.CullMode = desc.cullMode;
	raster.FillMode = D3D12_FILL_MODE_SOLID;
	// 近い・遠いクリップ面の外を、GPUが切り捨てる(零のままだと、切らずに、奥行きを0〜1に押し込むだけになる)
	// 平面反射の「斜めの近クリップ面」(水面より下を描かない)が、これで効く
	raster.DepthClipEnable = TRUE;

	D3D12_DEPTH_STENCIL_DESC depth{};
	depth.DepthEnable = desc.depthTest;
	depth.DepthWriteMask = desc.depthWriteMask;
	depth.DepthFunc = desc.depthFunc;

	// ⑥ PSOの母体(ブレンドだけが、まだ入っていない)
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = rootSignature_.Get();
	psoDesc.InputLayout = inputLayout;
	psoDesc.VS = { vertexShaderBlob_->GetBufferPointer(), vertexShaderBlob_->GetBufferSize() };
	psoDesc.PS = { pixelShaderBlob_->GetBufferPointer(), pixelShaderBlob_->GetBufferSize() };
	psoDesc.RasterizerState = raster;
	psoDesc.DepthStencilState = depth;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
	//書き込むRTVの情報
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	psoDesc.PrimitiveTopologyType = ToTopologyType(desc.topology);
	psoDesc.SampleDesc.Count = 1;
	psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	// ⑦ 母体をコピーして、BlendStateだけ差し替えて、モードの数だけ作る(切り替えられない種類は、Noneだけ)
	for (int i = 0; i < kCountOfBlendMode; ++i) {
		if (!desc.blendSwitchable && i != kBlendModeNone) {
			continue;
		}

		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescCopy = psoDesc;           // 母体をコピー
		psoDescCopy.BlendState = MakeBlendDesc(static_cast<BlendMode>(i));  // ブレンドだけ差し替え
		HRESULT hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&pipelineStates_[i]));
		assert(SUCCEEDED(hr));

		// 深度を書き込まない版も作る(半透明用。深度テストは残るので、不透明な物には隠れる)
		if (desc.makeNoDepthWriteVariant) {
			psoDescCopy.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
			hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&pipelineStatesNoDepthWrite_[i]));
			assert(SUCCEEDED(hr));
		}
	}
}

ID3D12PipelineState* GraphicsPipeline::GetPipelineState(BlendMode blend, bool depthWrite) const {
	// ブレンドを切り替えられないパイプラインは、常にNone
	if (!blendSwitchable_) {
		blend = kBlendModeNone;
	}
	// 深度を書かない版があるときだけ、専用の棚から選ぶ
	if (!depthWrite && hasNoDepthWriteVariant_) {
		return pipelineStatesNoDepthWrite_[blend].Get();
	}
	return pipelineStates_[blend].Get();
}

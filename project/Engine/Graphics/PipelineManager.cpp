#include "PipelineManager.h"
#include "Graphics/Pipeline/PipelineDefinitions.h"
#include <cassert>

std::unique_ptr<PipelineManager> PipelineManager::sInstance_ = nullptr;
PipelineManager* PipelineManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<PipelineManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void PipelineManager::Terminate() {
	sInstance_.reset(); // ここで確実にComPtr達が解放される
}

void PipelineManager::Initialize(ID3D12Device* device) {
	//PSOの設定(種類ごとの「説明」を渡して作らせる。新しい種類を足すときは、ここに1行足す)
	pipelines_[static_cast<size_t>(PipelineKind::Object3D)].Initialize(device, MakeObject3DPipelineDesc());     //3dObeject対応
	pipelines_[static_cast<size_t>(PipelineKind::Sprite)].Initialize(device, MakeSpritePipelineDesc());         //2dSprite対応
	pipelines_[static_cast<size_t>(PipelineKind::Primitive)].Initialize(device, MakePrimitivePipelineDesc());   //Primitive(線)対応
	pipelines_[static_cast<size_t>(PipelineKind::Particle)].Initialize(device, MakeParticlePipelineDesc());     //Particle(StructuredBufferのインスタンシング)対応
	pipelines_[static_cast<size_t>(PipelineKind::Sky)].Initialize(device, MakeSkyPipelineDesc());               //空(Skysphere)対応
	pipelines_[static_cast<size_t>(PipelineKind::Water)].Initialize(device, MakeWaterPipelineDesc());           //水(Water)対応

	// ブレンドモードの初期値(切り替えられない種類は、Noneで固定)
	for (size_t i = 0; i < kPipelineKindCount; ++i) {
		currentBlend_[i] = pipelines_[i].IsBlendSwitchable() ? kBlendModeNormal : kBlendModeNone;
	}
}

void PipelineManager::Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind) {
	// 種類ごとに記憶しているブレンドモード(SetBlendMode で決めたもの)で、バインドする
	Bind(commandList, kind, currentBlend_[static_cast<size_t>(kind)]);
}

void PipelineManager::Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind, BlendMode requestedBlend) {
	const size_t index = static_cast<size_t>(kind);
	const GraphicsPipeline& p = pipelines_[index];

	// ブレンドを切り替えられない種類(Primitive)は、NoneのPSOしか作っていないので、常にNone固定にする
	const BlendMode blendMode = p.IsBlendSwitchable() ? requestedBlend : kBlendModeNone;

	// 深度書き込みの設定が効くのは、「深度を書かない版」を持つ種類だけ(今はObject3D)
	// 持たない種類は、設定が変わってもPSOは同じなので、trueに固定して、無駄な再設定を防ぐ
	const bool depthWrite = p.HasNoDepthWriteVariant() ? depthWrite3D_ : true;

	// 同じ種類が連続している場合は何もしない（軽量化、必須ではないが安全）
	if (!firstBind_ && boundKind_ == kind && boundBlend_ == blendMode && boundDepthWrite_ == depthWrite) return;

	//種類が変わったとき」だけ、RootSignatureなどを設定する
	//        (ブレンドモードだけ変わる場合はPSOの差し替えだけ行う)
	if (firstBind_ || boundKind_ != kind) {
		commandList->SetGraphicsRootSignature(p.GetRootSignature());
		commandList->IASetPrimitiveTopology(p.GetTopology());
	}

	//ブレンドモードと深度書き込みの設定に合うPSOを選ぶ
	commandList->SetPipelineState(p.GetPipelineState(blendMode, depthWrite));

	boundKind_ = kind;
	boundBlend_ = blendMode;
	boundDepthWrite_ = depthWrite;
	firstBind_ = false;
}

#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include <wrl.h>
#include <memory>
#include"Base/ComPtr.h"
#include "Graphics/Pipeline/BlendMode.h"
#include "Graphics/Pipeline/GraphicsPipeline.h"

//どの種類の描画を行うのかを表している
// 新しい種類を足すときは、Countの1つ上に足して、PipelineDefinitions.h / Definitions/ / PipelineManager::Initialize も足す
enum class PipelineKind {
	Object3D, // Triangle, Sphere共通（Material, WVP, Camera,Texture, DirectionalLight,CameraForPS）
	Sprite,   // Sprite用（Material, WVP, Texture）
	Primitive,//Line,
	Particle,// Particle用(StructuredBufferでインスタンシング)
	Sky,     // 空(Skysphere)用（Camera, Texture）
	Water,   // 水(Water)用（WorldTransform, Camera, WaterData, CameraForPS, 環境マップ）
	// 種類の数(利用してはいけない)。PipelineKindを足すときは、この1つ上に足す
	Count,
};

// PipelineKindの種類数(PipelineKind::Countから自動で決まる)
static constexpr size_t kPipelineKindCount = static_cast<size_t>(PipelineKind::Count);

class PipelineManager {
public:

	static PipelineManager* GetInstance();
	static void Terminate();

	// Pipelineの初期化
	void Initialize(ID3D12Device* device);

	// commandListに対し、指定種類のPSO/RootSignatureが既に設定済みでなければセットする
	void Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind);

	// ブレンドモードを、引数で指定してバインドする(種類ごとの設定 SetBlendMode は使わない)
	// パーティクルのように、同じ種類の中で、描く物ごとにブレンドを変えたいときに使う
	// ブレンドだけが変わるときは、PSOの差し替えだけ(RootSignatureと、設定済みのルートパラメーターは、そのまま)
	void Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind, BlendMode blendMode);

	static void SetBlendMode(PipelineKind kind, BlendMode mode) {
		GetInstance()->currentBlend_[static_cast<size_t>(kind)] = mode;
	}

	//現在の設定を確認したいとき用
	static BlendMode GetBlendMode(PipelineKind kind) {
		return GetInstance()->currentBlend_[static_cast<size_t>(kind)];
	}

	// 深度書き込みのON/OFFを設定する(メモを書くだけ。実際にPSOを選ぶのはBind)
	// 「深度を書かない版」を持つ種類(今はObject3Dだけ)に効く
	// 半透明を描くときはfalse(深度テストはそのまま。深度バッファだけ書き換えない)。既定はtrue
	static void SetDepthWrite3D(bool enable) {
		GetInstance()->depthWrite3D_ = enable;
	}
	static bool GetDepthWrite3D() {
		return GetInstance()->depthWrite3D_;
	}

	void ResetBoundState() {
		boundKind_ = PipelineKind::Object3D;
		boundBlend_ = kBlendModeNormal;
		boundDepthWrite_ = true;
		firstBind_ = true;
	}

private:

	PipelineManager(const PipelineManager&) = delete;
	PipelineManager& operator=(const PipelineManager&) = delete;

	static std::unique_ptr<PipelineManager> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class PipelineManager;
	};
	explicit PipelineManager(ConstructorKey) {}

private:
	~PipelineManager() = default;
	friend std::default_delete<PipelineManager>;

	// 種類ごとのパイプライン(添字はPipelineKindの値)
	// 作り方の違いは、種類ごとの「説明」(Graphics/Pipeline/Definitions/)に書いてある
	GraphicsPipeline pipelines_[kPipelineKindCount];

	// 前回のBindで設定した描画の種類。
	// 同じ設定の再バインドを省略するために使用する。
	PipelineKind boundKind_ = PipelineKind::Object3D;

	// 前回のBindで使用したブレンドモード。
	// 現在の設定と比較し、PSOの切り替えが必要か判断する。
	BlendMode boundBlend_ = kBlendModeNormal;

	// 前回のBindで使用したPSOの深度書き込み設定。
	// 設定変更の有無を判断するために使用する
	bool boundDepthWrite_ = true;

	// 初回のBindでは、前回の設定が存在しないため、
	// RootSignatureなどを必ず設定する。
	bool firstBind_ = true;

	// 種類ごとに、現在選択されているブレンドモードを記憶する。
	// Initializeで、切り替えられる種類はNormal、切り替えられない種類(Primitive)はNoneにする。
	BlendMode currentBlend_[kPipelineKindCount] = {};

	// 深度書き込み設定。
	// falseの場合は、深度テストを維持したまま深度を書き込まないPSOを使用する。
	// 「深度を書かない版」を持たない種類には影響しない。
	bool depthWrite3D_ = true;
};

//PipelineManager:: も PipelineKind:: も書かずに呼べるグローバル関数
//        中身はPipelineManager::SetBlendMode(kind, mode)を呼んでいるだけ
//        使用例: SetBlendMode3D(kBlendModeAdd);
inline void SetBlendMode3D(BlendMode mode) {
	PipelineManager::SetBlendMode(PipelineKind::Object3D, mode);
}
inline void SetBlendMode2D(BlendMode mode) {
	PipelineManager::SetBlendMode(PipelineKind::Sprite, mode);
}

//        使用例: SetDepthWrite3D(false); (半透明を描く間だけ。ModelBatcher::Flushが自動で切り替える)
inline void SetDepthWrite3D(bool enable) {
	PipelineManager::SetDepthWrite3D(enable);
}

#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include <wrl.h>
#include <memory>
#include"Base/ComPtr.h"

enum BlendMode {
	//ブレンドなし
	kBlendModeNone,
	//通常αブレンド
	kBlendModeNormal,
	//加算
	kBlendModeAdd,
	//減算
	kBlendModeSubtract,
	//乗算
	kBlendModeMultiply,
	//スクリーン
	kBlendModeScreen,
	// ブレンドモードの種類数。
    // 配列サイズやPSO作成ループに使用する。
    // 実際のブレンドモードとしては使用しない。
	//個数用(利用してはいけない)
	kCountOfBlendMode,
};

//どの種類の描画を行うのかを表している
enum class PipelineKind {
	Object3D, // Triangle, Sphere共通（Material, WVP, Camera,Texture, DirectionalLight,CameraForPS）
	Sprite,   // Sprite用（Material, WVP, Texture）
	Primitive,//Line,
	Particle,// Particle用(StructuredBufferでインスタンシング)
};

// PipelineKindの種類数。
// PipelineKindを追加・削除した場合は、この数と配列の初期値も確認する。
static constexpr size_t kPipelineKindCount = 4;

class PipelineManager {
public:

	static PipelineManager* GetInstance();
	static void Terminate();

	// Pipelineの初期化
	void Initialize(ID3D12Device* device);

	// commandListに対し、指定種類のPSO/RootSignatureが既に設定済みでなければセットする
	void Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind);

	static void SetBlendMode(PipelineKind kind, BlendMode mode) {
		GetInstance()->currentBlend_[static_cast<size_t>(kind)] = mode;
	}

	//現在の設定を確認したいとき用
	static BlendMode GetBlendMode(PipelineKind kind) {
		return GetInstance()->currentBlend_[static_cast<size_t>(kind)];
	}

	// Object3Dの深度書き込みのON/OFFを設定する(メモを書くだけ。実際にPSOを選ぶのはBind)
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

	/// <summary>
	/// グラフィックパイプライン生成
	/// </summary>

	void CreateObject3DPipeline(ID3D12Device* device);//3D　Object描画パイプライン生成
	void CreateSpritePipeline(ID3D12Device* device);//2D　Sprite描画パイプライン生成
	void CreatePrimitivePipeline(ID3D12Device* device);// 線の描画パイプライン生成　デバックで主に使用
	void CreateParticlePipeline(ID3D12Device* device);// Particle描画パイプライン生成

	//ブレンドモードからBlendStateを作る関数
	static D3D12_BLEND_DESC MakeBlendDesc(BlendMode mode);

	struct PipelineSet {
		// シェーダーに渡すリソースや、ルートパラメーターの構成
		ComPtr<ID3D12RootSignature> rootSignature;

		// ブレンドモードごとのPSO
		// 配列のインデックスはBlendModeの値に対応する
		ComPtr<ID3D12PipelineState> pipelineStates[kCountOfBlendMode];

		// 深度書き込みを無効にしたPSO。
		// Object3Dの半透明描画などに使用する。
		// SpriteとPrimitiveでは使用しない
		ComPtr<ID3D12PipelineState> pipelineStatesNoDepthWrite[kCountOfBlendMode];

		// コンパイル済み頂点シェーダー
		ComPtr<IDxcBlob> vertexShaderBlob;
		
		// コンパイル済みピクセルシェーダー
		ComPtr<IDxcBlob> pixelShaderBlob;
	};

	PipelineSet object3DPipeline_;
	PipelineSet spritePipeline_;
	PipelineSet primitivePipeline_;
	PipelineSet particlePipeline_;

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
	

	// 描画の種類ごとに、現在選択されているブレンドモードを記憶する。
    // Object3DとSpriteは設定を変更できる。
    // PrimitiveはNoneのPSOのみ使用するため、Bind時にNoneへ固定する。
	BlendMode currentBlend_[kPipelineKindCount] = {
		kBlendModeNormal, // Object3D
		kBlendModeNormal, // Sprite
		kBlendModeNone,   // Primitive(固定)
		kBlendModeNormal, // Particle
	};

	// Object3Dの深度書き込み設定。
    // falseの場合は、深度テストを維持したまま深度を書き込まないPSOを使用する。
    // SpriteとPrimitiveには影響しない。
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
inline void SetBlendModeParticle(BlendMode mode) {
	PipelineManager::SetBlendMode(PipelineKind::Particle, mode);
}

//        使用例: SetDepthWrite3D(false); (半透明を描く間だけ。ModelBatcher::Flushが自動で切り替える)
inline void SetDepthWrite3D(bool enable) {
	PipelineManager::SetDepthWrite3D(enable);
}
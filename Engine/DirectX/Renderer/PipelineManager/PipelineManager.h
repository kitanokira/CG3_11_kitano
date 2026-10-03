#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include <wrl.h>
#include <memory>
#include"../../ComPtr.h"

//前方宣言
class DXCManager;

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
	//個数用(利用してはいけない)
	kCountOfBlendMode, 
};


enum class PipelineKind {
	Object3D, // Triangle, Sphere共通（Material, WVP, Camera,Texture, DirectionalLight,CameraForPS）
	Sprite,   // Sprite用（Material, WVP, Texture）
	Primitive,//Line,
};

static constexpr size_t kPipelineKindCount = 3;

class PipelineManager {
public:

	static PipelineManager* GetInstance();
	static void Terminate();

	// Pipelineの初期化
	void Initialize(ID3D12Device* device, DXCManager* dxcManager);

	// commandListに対し、指定種類のPSO/RootSignatureが既に設定済みでなければセットする
	void Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind);

	static void SetBlendMode(PipelineKind kind, BlendMode mode) {
		GetInstance()->currentBlend_[static_cast<size_t>(kind)] = mode;
	}

	//現在の設定を確認したいとき用
	static BlendMode GetBlendMode(PipelineKind kind) {
		return GetInstance()->currentBlend_[static_cast<size_t>(kind)];
	}

	void ResetBoundState() {
		boundKind_ = PipelineKind::Object3D;
		boundBlend_ = kBlendModeNormal;
		firstBind_ = true;
	}

private:

	PipelineManager(const PipelineManager&) = delete;
	PipelineManager& operator=(const PipelineManager&) = delete;

	static std::unique_ptr<PipelineManager> sInstance_;

	PipelineManager() = default;
	~PipelineManager() = default;
	friend std::default_delete<PipelineManager>;

	/// <summary>
	/// グラフィックパイプライン生成
	/// </summary>

	void CreateObject3DPipeline(ID3D12Device* device, DXCManager* dxcManager);//3D　Object描画パイプライン生成
	void CreateSpritePipeline(ID3D12Device* device, DXCManager* dxcManager);//2D　Sprite描画パイプライン生成
	void CreatePrimitivePipeline(ID3D12Device* device, DXCManager* dxcManager);// 線の描画パイプライン生成　デバックで主に使用

	//ブレンドモードからBlendStateを作る関数
	static D3D12_BLEND_DESC MakeBlendDesc(BlendMode mode);

	struct PipelineSet {
		ComPtr<ID3D12RootSignature> rootSignature;
		ComPtr<ID3D12PipelineState> pipelineStates[kCountOfBlendMode];
		ComPtr<IDxcBlob> vertexShaderBlob;
		ComPtr<IDxcBlob> pixelShaderBlob;
	};

	PipelineSet object3DPipeline_;
	PipelineSet spritePipeline_;
	PipelineSet primitivePipeline_;

	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};

	PipelineKind boundKind_ = PipelineKind::Object3D;
	BlendMode boundBlend_ = kBlendModeNormal;
	bool firstBind_ = true;

	//Object3D全体・Sprite全体でそれぞれ共通のブレンドになる
	BlendMode currentBlend_[kPipelineKindCount] = {
		kBlendModeNormal, // Object3D
		kBlendModeNormal, // Sprite
		kBlendModeNone,   // Primitive(固定)
	};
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
#pragma once
#include <d3d12.h>
#include <stdint.h>
#include "Base/ComPtr.h"
#include "Math/WorldTransform.h"
#include "Render/Renderable.h"

class Camera;
class ObjModel;

/// <summary>
/// 水の見た目を決める値(UnityのMaterialのPropertiesにあたる)
/// 値を変えると、次のUpdateでGPUへ反映される
/// </summary>
struct WaterParams {
	Vector4 color = { 0.0f, 0.0f, 0.0f, 1.0f };   // 水の色(反射が弱い、真上から見たときの色)
	float reflectivity = 0.04f;                         // 正面から見たときの、空の映り込みの強さ(F0)。水は0.04前後
	float normalStrength = 0.3f;                        // 波(法線の揺れ)の強さ。0で平ら
	float tiling = 0.1f;                                // 1ワールド単位あたりの、法線マップのタイル数(0.1 = 10単位で1タイル)
	float flowSpeed = 0.03f;                            // 流れる速さ(1秒で、読む位置が動く量)
};

/// <summary>
/// 水。好きなモデル(板・球・池の形など)を、水用のシェーダー(PipelineKind::Water)で描く
/// ObjModelのMaterialやテクスチャは使わず、見た目はWaterParamsで決まる
/// Renderable(フェーズ: Opaque)。作ると RenderSystem が、視点ごとに自動で描く(シーンは Draw を呼ばなくてよい)
/// 使い方: SetModel でモデルを渡し、シーンのUpdate()で Update() を呼ぶ
/// </summary>
class Water : public Renderable {
public:
	/// <summary>定数バッファを作る</summary>
	Water();
	~Water() = default;

	/// <summary>
	/// 描くモデルを設定する(持ち主ではない。ModelManager::LoadModel が返したものを渡す)
	/// nullptr のあいだは、何も描かれない
	/// </summary>
	void SetModel(ObjModel* model) {
		model_ = model;
	}
	ObjModel* GetModel() const {
		return model_;
	}

	/// <summary>
	/// 法線マップ(波の模様)を設定する。Engine::LoadTexture(path, false) が返したハンドルを渡す
	/// 設定しないあいだは、揺れない(平らな水面)
	/// </summary>
	void SetNormalMap(uint32_t textureHandle) {
		normalMapHandle_ = static_cast<int>(textureHandle);
	}

	/// <summary>
	/// 行列とWaterParamsをGPUへ送る(毎フレーム、シーンのUpdateで呼ぶ)
	/// </summary>
	void Update();

	/// <summary>
	/// 描く(その場で描画コマンドを積む。RenderSystem が呼ぶ。RenderTexture に手で描く時は、直接呼んでもよい)
	/// モデルが未設定のあいだは、何もしない
	/// </summary>
	void Draw(const Camera& camera) override;

	/// <summary>
	/// ImGuiで、位置・大きさ・回転と、水の見た目を編集するUIを表示する
	/// </summary>
	void DrawImGui(const char* label = "Water");

	// 位置・回転・大きさ(行列の転送は、Updateが行う)
	WorldTransform transform;

	// 水の見た目(直接いじってよい。次のUpdateで反映される)
	WaterParams params;

private:
	// GPUに転送するデータ(PS用)。Water.PS.hlslのWaterDataと、並びを必ず合わせる
	struct WaterData {
		Vector4 color;
		float reflectivity;
		float normalStrength;
		float tiling;
		float time;         // 流れの計算に使う、経過秒
		float flowSpeed;
		float padding[3];   // 16byteアライメント調整用
	};

	ObjModel* model_ = nullptr;
	int normalMapHandle_ = -1;   // 法線マップ(TextureManagerのハンドル)。-1 = 未設定
	float time_ = 0.0f;          // 経過秒(Updateで積算する。スロー演出にも連動する)

	ComPtr<ID3D12Resource> constBuffer_;
	WaterData* constMap_ = nullptr;
};

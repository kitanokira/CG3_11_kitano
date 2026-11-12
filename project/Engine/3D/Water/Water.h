#pragma once
#include <d3d12.h>
#include <stdint.h>
#include "Base/ComPtr.h"
#include "Math/WorldTransform.h"
#include "Render/Renderable.h"
#include "Render/PlanarReflection.h"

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
	float reflectionDistortion = 0.03f;                 // 平面反射の画像を、波の傾きで、ずらして読む量(normalStrength と掛け算。0で、ずれない)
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
	/// 平面反射を使う(シーンの Initialize で1回だけ。呼ばなければ、今までどおり、空の画像だけが映る)
	/// 反射する平面は、水の高さ(ワールドの y)の、水平な面(板の水・湖向き。立体的なモデルには向かない)
	/// 反射の画像は、画面を描くカメラから見たときだけ作られる(ほかのカメラや、カメラが水中のときは、空の画像)
	/// </summary>
	/// <param name="width">反射の画像の幅(画面の半分で足りる。大きいほど、くっきりして、重い)</param>
	/// <param name="height">反射の画像の高さ</param>
	void EnableReflection(uint32_t width = 640, uint32_t height = 360);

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
	// GPUに転送するデータ(VS と PS 用)。Water.hlsliのWaterDataと、並びを必ず合わせる
	struct WaterData {
		Vector4 color;
		float reflectivity;
		float normalStrength;
		float tiling;
		float time;                 // 流れの計算に使う、経過秒
		float flowSpeed;
		uint32_t useReflection;     // 1なら、反射の画像を使う。0なら、空の画像(環境マップ)を使う
		float reflectionDistortion;
		float padding;              // 16byteアライメント調整用
		Matrix4x4 reflectionViewProjection;   // 反射カメラの View × Projection(反射の画像の、読む位置を求める)
	};
	static_assert(sizeof(WaterData) == 112, "Water.hlsliのWaterDataと大きさが違う");

	ObjModel* model_ = nullptr;
	int normalMapHandle_ = -1;   // 法線マップ(TextureManagerのハンドル)。-1 = 未設定
	float time_ = 0.0f;          // 経過秒(Updateで積算する。スロー演出にも連動する)

	// 値の用紙は2枚ある。1フレームの中で、反射なしの視点と、反射ありの視点の両方で、同じ水を描く場合があるため
	// (描画命令は記録だけで、GPUが実行するのはあと。用紙が1枚だと、最後に書いた値が、全部の描画に使われてしまう)
	ComPtr<ID3D12Resource> constBuffer_;          // 反射なし用(useReflection = 0)
	WaterData* constMap_ = nullptr;
	ComPtr<ID3D12Resource> constBufferReflect_;   // 反射あり用(useReflection = 1)。EnableReflection のときに作る
	WaterData* constMapReflect_ = nullptr;

	PlanarReflection reflection_;                 // 反射カメラと、その画像
};

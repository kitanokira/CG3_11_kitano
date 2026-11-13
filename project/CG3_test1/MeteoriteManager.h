#pragma once
#include "Meteorite.h"
#include <memory>
#include <string>
#include <vector>

// 隕石の管理(Unityでいう、Object Pool つきのスポナー)。
// 決まった間隔で、着地する範囲の中に、決めた角度で隕石を落とす。着地した隕石は、次の出現で使い回す。
// 出現位置は、着地点から、向きを逆にたどって求める(角度を変えても、必ず着地範囲に落ちる)。
class MeteoriteManager {
public:
	// ImGuiで編集する設定(段階4で、JSONに保存する予定)
	struct Settings {
		uint32_t maxCount = 10;               // 同時に何体まで出すか(着地して空いたら、また出す)
		float spawnInterval = 0.5f;           // 何秒ごとに1体出すか
		float spawnHeight = 20.0f;            // 出現する高さ
		Vector2 landingRange = { 15.0f, 15.0f };   // 着地する範囲(原点から ±X, ±Z)。段階3で「水の大きさ × 割合」に変える
		float tiltDeg = 30.0f;                // 傾き(真下から何度倒すか。0 = 真下。kMaxTiltDeg までに制限)
		float tiltRandomDeg = 10.0f;          // 傾きのばらつき(±)
		float yawDeg = 0.0f;                  // 方位(上から見て、どちらへ倒すか。0 = +X、90 = +Z)
		float yawRandomDeg = 20.0f;           // 方位のばらつき(±)
		float speedMin = 8.0f;                // 速さの範囲(m/s。隕石ごとに、この中から決まる)
		float speedMax = 12.0f;
		float scale = 0.6f;                   // 隕石の大きさ(球の半径)
		uint32_t trailCountPerFrame = 2;      // 1フレームに、隕石ごとに出す軌跡の粒の数
		Vector4 color = { 1.0f, 0.5f, 0.3f, 1.0f };   // 隕石の色(全部の隕石で、1つの Material を共有する)
	};

	// 傾きの上限(度)。90度で水平になり、いつまでも着地しないので、それより小さくする
	static constexpr float kMaxTiltDeg = 80.0f;

	/// <summary>
	/// 最初に1回だけ: 共有の Material を作り、隕石を maxCount 個、作っておく
	/// </summary>
	/// <param name="model">隕石のモデル(ModelManager::LoadModel が返したもの)</param>
	/// <param name="trailGroupName">軌跡の粒を入れるパーティクルグループの名前(先に CreateParticleGroup しておく)</param>
	void Initialize(ObjModel* model, const std::string& trailGroupName);

	/// <summary>
	/// 毎フレーム: 間隔が来たら1体出し、全部の隕石を動かす
	/// </summary>
	void Update(float deltaTime);

	/// <summary>
	/// ImGuiで、設定を編集するUIを出す(現在のImGuiの窓の中に出る。USE_IMGUIがない構成では、何もしない)
	/// </summary>
	void DrawImGui();

	// 設定(直接書き換えてよい。色だけは、DrawImGui か ApplyColor で Material へ送る)
	Settings settings;

	// settings.color を、共有の Material へ送る
	void ApplyColor();

private:
	// 空いている隕石を1つ出す(空きがなく、数が maxCount 未満なら、新しく作る)。出せたら true
	bool SpawnOne();

	// 今、飛んでいる隕石の数
	uint32_t CountActive() const;

	ObjModel* model_ = nullptr;      // 隕石のモデル(持ち主ではない)
	std::string trailGroupName_;     // 軌跡のグループ名
	float spawnTimer_ = 0.0f;        // 前回の出現からの経過時間(秒)

	// 宣言の順番が大事: Material を先に宣言する(壊れる順は、宣言の逆。隕石が先に壊れ、Material があとに壊れる)
	Material material_;                                 // 全部の隕石で共有する Material
	std::vector<std::unique_ptr<Meteorite>> meteorites_;   // 隕石の置き場(使い回す。減らさない)
};

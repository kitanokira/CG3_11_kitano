#pragma once
#include <Engine.h>

// 隕石1個。見た目(Object3D)と、粒を出すエミッター(軌跡・水しぶきの水滴・水しぶきの霧)を持つ。
// MeteoriteManagerが、使い回し(作るのは最初だけ。着地したら非表示にして、次の出現で再利用)で管理する。
// Object3Dがコピー・ムーブできないので、隕石もコピー・ムーブできない(unique_ptrで持つ)。
class Meteorite {
public:
	// 粒を入れるパーティクルグループの名前(シーンが、この名前でグループを作る)
	static constexpr const char* kTrailGroupName = "meteorTrail";        // 軌跡
	static constexpr const char* kSplashDropGroupName = "splashDrop";    // 水しぶき: 飛び散る水滴
	static constexpr const char* kSplashMistGroupName = "splashMist";    // 水しぶき: ふわっと広がる霧

	// 1回(または1フレーム)に出す粒の数(MeteoriteManagerの設定から、毎フレーム渡す = ImGuiの変更がすぐ効く)
	struct EmitCounts {
		uint32_t trailPerFrame = 0;   // 軌跡: 1フレームに出す数
		uint32_t splashDrop = 0;      // 着地したときに、1回だけ出す水滴の数
		uint32_t splashMist = 0;      // 着地したときに、1回だけ出す霧の数
	};

	/// <param name="model">見た目のモデル(持ち主ではない。ModelManagerが持つ)</param>
	explicit Meteorite(ObjModel* model);

	/// <summary>
	/// 出現させる(位置と速度を決めて、表示する)
	/// </summary>
	void Spawn(const Vector3& position, const Vector3& velocity);

	/// <summary>
	/// 毎フレーム: 速度で進み、軌跡を出す。y = 0 を通り過ぎたら、着地として水しぶきを出し、非表示にする
	/// </summary>
	void Update(float deltaTime, const EmitCounts& counts);

	// 飛んでいる最中か(false なら、空いているので、次の出現に使える)
	bool IsActive() const { return isActive_; }

	// 見た目の Material を設定する(管理クラスが持つ、共有の Material。隕石より長く生きること)
	void SetMaterial(Material* material) { object_.SetMaterial(material); }

	// 見た目の大きさ(球の半径。sphere.obj は半径1)
	void SetScale(float scale) { object_.transform.scale_ = { scale, scale, scale }; }

private:
	// 着地した: ちょうど y = 0 の点で水しぶきを出して、非表示にする
	void Land(const EmitCounts& counts);

	Object3D object_;               // 見た目と位置
	ParticleEmitter trail_;         // 軌跡(毎フレーム、今の位置に粒を出す)
	ParticleEmitter splashDrop_;    // 水しぶきの水滴(着地のときに1回)
	ParticleEmitter splashMist_;    // 水しぶきの霧(着地のときに1回)
	Vector3 velocity_{};            // 速度(m/s)
	bool isActive_ = false;         // 飛んでいる最中か
};

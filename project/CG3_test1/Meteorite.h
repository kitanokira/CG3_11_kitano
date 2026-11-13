#pragma once
#include <Engine.h>

// 隕石1個。見た目(Object3D)と、軌跡を出すエミッター(ParticleEmitter)を1つずつ持つ。
// MeteoriteManagerが、使い回し(作るのは最初だけ。着地したら非表示にして、次の出現で再利用)で管理する。
// Object3Dがコピー・ムーブできないので、隕石もコピー・ムーブできない(unique_ptrで持つ)。
class Meteorite {
public:
	/// <param name="model">見た目のモデル(持ち主ではない。ModelManagerが持つ)</param>
	/// <param name="trailGroupName">軌跡の粒を入れるパーティクルグループの名前</param>
	Meteorite(ObjModel* model, const std::string& trailGroupName);

	/// <summary>
	/// 出現させる(位置と速度を決めて、表示する)
	/// </summary>
	void Spawn(const Vector3& position, const Vector3& velocity);

	/// <summary>
	/// 毎フレーム: 速度で進み、軌跡を出す。y が 0 以下になったら、着地として非表示にする
	/// </summary>
	/// <param name="trailCountPerFrame">このフレームに出す、軌跡の粒の数</param>
	void Update(float deltaTime, uint32_t trailCountPerFrame);

	// 飛んでいる最中か(false なら、空いているので、次の出現に使える)
	bool IsActive() const { return isActive_; }

	// 見た目の Material を設定する(管理クラスが持つ、共有の Material。隕石より長く生きること)
	void SetMaterial(Material* material) { object_.SetMaterial(material); }

	// 見た目の大きさ(球の半径。sphere.obj は半径1)
	void SetScale(float scale) { object_.transform.scale_ = { scale, scale, scale }; }

private:
	Object3D object_;         // 見た目と位置
	ParticleEmitter trail_;   // 軌跡(毎フレーム、今の位置に粒を出す)
	Vector3 velocity_{};      // 速度(m/s)
	bool isActive_ = false;   // 飛んでいる最中か
};

#pragma once
#include <Engine.h>

// 泡が破裂したときの、爆発の演出。半透明の球が、爆発の範囲まで広がりながら、消えていく。
// 見た目だけ(ダメージは、GamePlayScene::ExplodeChain が与える)。球の大きさ = 爆発の範囲なので、どこまで届くかが目で分かる。
// ObjectPool で使い回す: 爆発のときに Start、消えたら自動で「空き」に戻る。
class Explosion {
public:
	/// <param name="model">球のモデル(持ち主ではない)。泡のモデルを使う</param>
	explicit Explosion(ObjModel* model);

	/// <summary>
	/// 始める
	/// </summary>
	/// <param name="position">爆発の中心</param>
	/// <param name="radius">爆発の範囲(球は、この大きさまで広がる)</param>
	void Start(const Vector3& position, float radius);

	/// <summary>
	/// 毎フレーム: 広がりながら、透明になっていく
	/// </summary>
	void Update(float deltaTime);

	// 演出の最中か(false なら、空いている)
	bool IsActive() const { return isActive_; }

private:
	Object3D object_;         // 見た目と位置
	float radius_ = 0.0f;     // 最後の大きさ(爆発の範囲)
	float timer_ = 0.0f;      // 始まってからの経過秒
	bool isActive_ = false;
};

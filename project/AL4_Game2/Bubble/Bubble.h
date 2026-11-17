#pragma once
#include <Engine.h>

class Enemy;

// 敵を閉じ込めている泡。針が当たると破裂して、まわりを巻き込む爆発になる。
// 泡は、閉じ込めた敵へのポインタを持つ(泡 → 敵 の関連付け)。敵の位置に、ついていく。
// 敵は ObjectPool の中で使い回されるだけで、壊れないので、ポインタが無効になることはない。
// ObjectPool で使い回す: 閉じ込めるときに Capture、破裂したら Burst で「空き」に戻す。
// (爆発のダメージと連鎖は、GamePlayScene::ExplodeChain が行う)
class Bubble {
public:
	/// <param name="model">泡のモデル(持ち主ではない。ModelManager が持つ)</param>
	explicit Bubble(ObjModel* model);

	/// <summary>
	/// 敵を閉じ込める(敵を「捕獲中」にして、泡を表示する)
	/// </summary>
	void Capture(Enemy* enemy);

	/// <summary>
	/// 毎フレーム: 閉じ込めた敵の位置に、ついていく
	/// </summary>
	void Update();

	/// <summary>
	/// 破裂する(閉じ込めた敵を自由にして、泡は消える)。1つの泡が破裂するのは、1回だけ
	/// </summary>
	void Burst();

	// ── 状態を読む ──
	bool IsActive() const { return isActive_; }   // 敵を閉じ込めている最中か(false なら、空いている)
	bool IsEnemyAlive() const;                    // 閉じ込めた敵が、まだ生きているか
	const Vector3& GetPosition() const { return object_.transform.translation_; }
	Collision::Sphere GetCollider() const;        // 当たり判定の球(針が当たる範囲)

private:
	Object3D object_;                  // 見た目と位置
	Enemy* capturedEnemy_ = nullptr;   // 閉じ込めている敵(持ち主ではない)
	bool isActive_ = false;
};

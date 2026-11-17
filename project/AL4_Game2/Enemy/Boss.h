#pragma once
#include <Engine.h>

// ボス(巨大なサメ)。倒すとゲームクリア。
// 泡弾では捕獲できない。泡の爆発に巻き込むことでだけ、ダメージを与えられる。
//
// 今は土台だけ: 出現・HP・プレイヤーを、ゆっくり追いかける・触れるとダメージ。
// TODO(仕様書 STEP 5): 攻撃のAIを足す。Update の中を、状態(enum class State)で分けるとよい
//   ・突進攻撃    : プレイヤーの方向を向く → 予備動作 → 高速で突進 → 短い隙
//   ・水しぶき攻撃: プレイヤーの方向を基準に、複数の水弾(BossProjectile)を撃つ
//   ・噛みつき攻撃: 余裕があれば
class Boss {
public:
	/// <summary>
	/// 最初に1回だけ: モデルを設定する(出現するまでは、隠しておく)
	/// </summary>
	/// <param name="model">見た目のモデル(持ち主ではない)。サメのモデルができるまでは、魚を大きくして代用する</param>
	void Initialize(ObjModel* model);

	/// <summary>
	/// 出現させる(HPを満タンにして、指定の位置に表示する)
	/// </summary>
	void Appear(const Vector3& position);

	/// <summary>
	/// 毎フレーム: プレイヤーを追いかける
	/// </summary>
	void Update(float deltaTime, const Vector3& playerPosition);

	/// <summary>
	/// ダメージを受ける(HPが0になると、倒されて消える)
	/// </summary>
	void TakeDamage(float damage);

	// ── 状態を読む ──
	bool IsActive() const { return isActive_; }       // 出現していて、まだ倒されていないか
	bool IsDefeated() const { return isDefeated_; }   // 倒されたか(ゲームクリアの判定に使う)
	float GetHp() const { return hp_; }
	Collision::Sphere GetCollider() const;            // 当たり判定の球

private:
	Object3D object_;          // 見た目と位置
	float hp_ = 0.0f;
	bool isActive_ = false;
	bool isDefeated_ = false;
};

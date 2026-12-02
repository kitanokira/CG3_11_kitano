#pragma once
#include <Engine.h>

// 通常敵(魚)。プレイヤーへ向かって泳ぎ、触れるとダメージを与える。
// 泡弾が当たると「捕獲中」になって動けなくなり、泡の爆発でダメージを受ける。
// ObjectPool で使い回す: 出すときに Spawn、HPが0になると、非表示になって「空き」に戻る。
class Enemy {
public:
	// 敵の状態(倒されたあとは、IsActive() が false になる)
	enum class State {
		Moving,     // 移動中: プレイヤーに向かって近づく
		Captured,   // 捕獲中: 泡に閉じ込められて、動けない
		KnockedBack,// 弾かれ中 : プレイヤー方向とは逆に弾かれる動き
	};

	/// <param name="model">魚のモデル(持ち主ではない。ModelManager が持つ)</param>
	explicit Enemy(ObjModel* model);

	/// <summary>
	/// 出現させる(HPを満タンにして、指定の位置に表示する)
	/// </summary>
	void Spawn(const Vector3& position);

	/// <summary>
	/// 毎フレーム: 移動中なら、プレイヤーへ近づく。捕獲中なら、その場で、もがく :弾かれ中なら　:プレイヤーから離れる
	/// </summary>
	void Update(float deltaTime, const Vector3& playerPosition);

	/// <summary>泡に閉じ込められた(Bubble::Capture が呼ぶ)。動きを止めて、少し浮く</summary>
	void OnCaptured();

	/// <summary>泡が割れて、自由になった(Bubble::Burst が呼ぶ)。また、プレイヤーを追いかける</summary>
	void OnReleased();

    /// <summary>プレイヤーにぶつかった(シーンが呼ぶ)</summary>
	void OnHitPlayer(const Vector3& playerPosition);

	/// <summary>
	/// ダメージを受ける
	/// </summary>
	/// <returns>このダメージで倒されたら true(シーンが、倒した数を数えるのに使う)</returns>
	bool TakeDamage(float damage);

	// ── 状態を読む ──
	bool IsActive() const { return isActive_; }                         // 出現しているか(false なら、空いている)
	bool IsCaptured() const { return state_ == State::Captured; }
	const Vector3& GetPosition() const { return object_.transform.translation_; }
	Collision::Sphere GetCollider() const;                              // 当たり判定の球

private:

	// 始める: 1回だけ。覚えて、状態を切り替える
	void KnockBack(const Vector3& direction);

	// 続ける: 毎フレーム。Update の case KnockedBack から呼ぶ
	void UpdateKnockBack(float deltaTime);      // 進める → 減速 → 時間切れなら Moving へ

	Object3D object_;                // 見た目と位置
	State state_ = State::Moving;
	float hp_ = 0.0f;
	bool isActive_ = false;


	Vector3 knockBackVelocity_ = { 0.0f,0.0f,0.0f };
	float knockBackTimer_ = 0.0f;
};

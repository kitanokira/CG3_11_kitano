#pragma once
#include"PlayerWake.h"
#include <Engine.h>

// プレイヤー(小舟)。移動・向き・HP・攻撃のタイミングを管理する。
// 弾そのものは持たない。「今、撃つか」を決めるだけで、弾を出すのはシーン(GamePlayScene)の仕事。
// Object3D を親子の2つに分けた
//   root_  : モデルなし。位置と向き(Y の回転)だけ。当たり判定・カメラ・弾の出る位置は、こちらを使う
//   model_ : 船のモデル。root_ の子で、傾き(Z の回転)だけを持つ
class Player {
public:
	/// <summary>
	/// 最初に1回だけ: モデルを設定して、原点に置く
	/// </summary>
	/// <param name="model">小舟のモデル(持ち主ではない。ModelManager が持つ)</param>
	void Initialize(ObjModel* model,ObjModel* cannon);

	/// <summary>
	/// 毎フレーム: キー入力で進んで曲がり、狙う点のほうへ狙いを向ける
	/// </summary>
	/// <param name="aimPoint">狙う点(マウスカーソルが指している、水面上の点)</param>
	void Update(float deltaTime, const Vector3& aimPoint);


	/// 泡弾を撃つタイミングなら true
	bool TryFireBubble(bool canUseMouse);

	/// 針を撃つタイミングなら true
	bool TryFireNeedle(bool canUseMouse);

	/// <summary>
	/// ダメージを受ける(無敵の間と、倒れたあとは、何も起きない)
	/// </summary>
	/// <returns>本当に HP が減ったら true(無敵の間に当たったときは false)</returns>
	bool TakeDamage(int damage);

	//後処理
	void Finalize();

	// ── 状態を読む ──
	const Vector3& GetPosition() const { return root_.transform.translation_; }
	const Vector3& GetForward() const { return forward_; }   // 向いている方向(長さ1)
	const Vector3& GetAimDirection() const {return aimDirection_;}//大砲の向き
	float GetYaw()const {return yaw_;}//船の向き

	Vector3 GetMuzzlePosition() const;                       // 弾が出る位置(船の少し前)
	Collision::Sphere GetCollider() const;                   // 当たり判定の球
	int GetHp() const { return hp_; }
	bool IsDead() const { return hp_ <= 0; }
	float GetNeedleCooldown() const { return needleCooldownTimer_; }   // 針を撃てるまでの残り秒(0なら撃てる)
	float GetSpeed() const {return speed_;}

private:
	// W / S か左スティックの上下で、速さを変える
	void UpdateSpeed(float deltaTime);
	// A / D か左スティックの左右で、向きを変える。戻り値は、旋回の入力 右 = +1 ～ 左 = -1
	float Turn(float deltaTime);
	// 今の向きと速さで進む(動ける範囲からは、出ない)
	void Move(float deltaTime);
	// 旋回中は、曲がる側へモデルを傾ける(速いほど大きく)。まっすぐ進むと、ゆっくり戻る
	void UpdateTilt(float deltaTime, float turnInput);
	// 大砲を回す
	void Aim(float deltaTime,const Vector3& aimPoint);


	Object3D root_;    // 親: 位置と向き。モデルなし(エンジンは、モデルのない Object3D を描かない)
	Object3D model_;   // 子: 船のモデル。傾きだけ
	Object3D cannon_;  // 孫: 大砲のモデル。大砲だけを回転させる

	float yaw_ = 0.0f; //船の向き
	float cannonYaw_ = 0.0f;//大砲の角度

	Vector3 forward_ = { 0.0f, 0.0f, 1.0f }; // 向いている方向(長さ1)
	Vector3 aimDirection_ = { 0.0f, 0.0f, 1.0f }; // 狙う方向(長さ1)
	float speed_ = 0.0f;                          // 今の速さ(前 = プラス、後ろ = マイナス)
	float tilt_ = 0.0f;                           // 今の傾き(ラジアン)

	int hp_ = 0;
	float bubbleFireTimer_ = 0.0f;           // 次に泡弾を撃てるまでの残り秒
	float needleCooldownTimer_ = 0.0f;       // 針を撃てるまでの残り秒
	float invincibleTimer_ = 0.0f;           // 無敵の残り秒

	PlayerWake wakeParticle_;
};

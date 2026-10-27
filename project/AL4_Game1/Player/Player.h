#pragma once
#include<Engine.h>
#include "../Timer/Timer.h"
#include "../GameConfig.h"

class Player {
public:
	void Initialize(ObjModel* bodyModel, ObjModel* basketModel);
	void Update();

	Vector3 GetPosition() const;
	int GetFacing() const {
		return facing_;
	}

	//当たり判定を作成して渡す
	Collision::AABB GetPlayerAABB() const;   
	Collision::AABB GetBasketAABB() const;

	// 硬直させる(duration 秒の間、動けなくなる)
	void Stun(float duration);
	bool IsStunned() const {
		return !stunTimer_.IsFinished();
	}

	// 下へ落ちている最中か(踏みつけの判定に使う)
	bool IsDescending() const {
		return !isGrounded_ && velocityY_ < 0.0f;
	}

	// 踏みつけたときの、小ジャンプ
	void Stomp();

	void SetSpeedScale(float scale) {
		speedScale_ = scale;
	}

	// リンゴを受けたときに呼ぶ(ダッシュのゲージが増える)
	void OnCatchApple();

	// ダッシュのゲージの割合(0.0 ~ 1.0)
	float GetDashGaugeRatio() const {
		return dashGauge_;
	}
	// いま、ダッシュしているか(ゲージの色を変えるのに使う)
	bool IsDashing() const {
		return isDashing_;
	}
private:
	//移動
	void Move();
	//旋回制御
	void UpdateTurn();

	// ジャンプ
	void UpdateJump(float deltaTime);

private:
	std::unique_ptr<Object3D> body_;     // 先に宣言(親)
	std::unique_ptr<Object3D> basket_;   // 体の子
	int facing_ = 0;   // 右 = +1、左 = -1、0 = まだ動いていない(最初は、Z方向を向いている)

	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;

	//当たり判定
	static constexpr Vector3 kBodyHalfSize_ = { 0.5f, 1.0f, 0.5f };
	static constexpr Vector3 kBasketHalfSize_ = { 0.65f, 0.35f, 0.5f };   // 横(X)を広げて、受けやすくした

	static constexpr float kTimeTurn = 0.2f;        // 旋回にかかる時間(秒)
	static constexpr float kPlayerSpeed_ = 6.0f;
	float speedScale_ = 1.0f;   // 移動速度の倍率(フィーバー中は大きくなる)
	static constexpr float kBasketOffset = 1.2f;
	static constexpr float kBasketOffsetY = kBodyHalfSize_.y - kBasketHalfSize_.y*1.5f;


	float velocityY_ = 0.0f;
	bool isGrounded_ = true;

	float kJumpSpeed_ = 13.0f;    // 跳ぶ瞬間の上向きの速さ
	static constexpr float kStompJumpSpeed_ = 6.5f;
	static constexpr float kGravity_ = 25.0f;     // 重力(1秒あたりに、速さが減る量)
	// 地面にいるときの、体の原点の高さ(足元が kGroundY に着く高さ)
	static constexpr float kStandY_ = GameConfig::kGroundY + kBodyHalfSize_.y;

	// ----- ダッシュ(ENTER を押しながら移動すると、速くなる。ゲージを使う) -----
	// 値は、ImGui のスライダーで、実行中に変えられる(気持ちのいい値を見つけるため)
	float dashGauge_ = 0.0f;                // ゲージ(0.0 ~ 1.0。最初は空)
	bool isDashing_ = false;                // いま、ダッシュしているか
	float dashSpeedScale_ = 1.8f;           // ダッシュ中の、移動の速さの倍率
	float dashDrainPerSecond_ = 0.4f;       // ダッシュ中に、1秒で減るゲージの量
	float gaugePerCatch_ = 0.15f;           // リンゴを1個受けたときに、増えるゲージの量
    float kDustInterval = 0.1f;   // ホコリを出す間隔(秒)
	float dustTimer_ = 0.0f;

	Timer stunTimer_;   // 硬直の残り時間(Start 前は長さ 0 なので、硬直していない扱い)
};
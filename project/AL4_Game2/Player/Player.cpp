#include "Player.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include <algorithm>
#include<cmath>

namespace {
	// マウスのボタン番号(Input::IsPressMouse などに渡す)
	constexpr int32_t kMouseLeft = 0;
	constexpr int32_t kMouseRight = 1;
	// current を target へ、最大 maxDelta だけ近づける(行き過ぎない)
	float MoveToward(float current, float target, float maxDelta) {
		if (current < target) {
			return (std::min)(current + maxDelta, target);
		}
		return (std::max)(current - maxDelta, target);
	}
}

void Player::Initialize(ObjModel* model) {
	model_.SetModel(model);
	model_.SetParent(&root_);
	root_.transform.translation_ = { 0.0f, 0.0f, 0.0f };
	hp_ = PlayerConfig::kMaxHp;
}

void Player::Update(float deltaTime, const Vector3& aimPoint) {
	//速さ→向き→進む→傾き→狙い
	UpdateSpeed(deltaTime);
	const float turnInput = Turn(deltaTime);
	Move(deltaTime);
	UpdateTilt(deltaTime, turnInput);
	Aim(aimPoint);

	// タイマーを進める(秒で管理する。フレーム数で数えると、FPSが変わったときに長さが変わってしまう)
	GameUtil::CountDown(bubbleFireTimer_, deltaTime);
	GameUtil::CountDown(needleCooldownTimer_, deltaTime);
	GameUtil::CountDown(invincibleTimer_, deltaTime);

	// 無敵の間は、点滅させる(残り時間 × 回数 を整数にして、偶数のときだけ表示する)
	const bool isBlinkHidden = (static_cast<int>(invincibleTimer_ * PlayerConfig::kBlinkPerSecond) % 2) == 1;
	model_.isVisible = !isBlinkHidden;
}

void Player::UpdateSpeed(float deltaTime) {
	const bool isForward = Input::IsKeyDown(DIK_W) || Input::IsKeyDown(DIK_UP);
	const bool isBack = Input::IsKeyDown(DIK_S) || Input::IsKeyDown(DIK_DOWN);

	float targetSpeed = 0.0f;           //何も押していない:止まる
	float rate = PlayerConfig::kDeceleration;//完成でゆっくり
	if (isForward && !isBack) {
		// W: 前へ加速する(後ろに進んでいる間は、まずブレーキ)
		targetSpeed = PlayerConfig::kMaxSpeed;
		rate = (speed_ < 0.0f) ? PlayerConfig::kBrakeDeceleration : PlayerConfig::kAcceleration;
	}

	else if (isBack && !isForward) {
		// S: ブレーキ。止まったあとは、ゆっくり下がる
		targetSpeed = -PlayerConfig::kReverseSpeed;
		rate = (speed_ > 0.0f) ? PlayerConfig::kBrakeDeceleration : PlayerConfig::kAcceleration;
	}

	speed_ = MoveToward(speed_, targetSpeed, rate * deltaTime);
}

float Player::Turn(float deltaTime) {
	// 右 = +1、左 = -1(両方押すと 0)
	float turnInput = 0.0f;
	if (Input::IsKeyDown(DIK_D) || Input::IsKeyDown(DIK_DOWN)) {
		turnInput += 1.0f;
	}
	if (Input::IsKeyDown(DIK_A) || Input::IsKeyDown(DIK_LEFT)) {
		turnInput -= 1.0f;
	}

	yaw_ += turnInput * PlayerConfig::kTurnSpeed * deltaTime;
	forward_ = GameUtil::YawToDirection(yaw_);
	root_.transform.rotation_.y = yaw_;
	return turnInput;
}

void Player::Move(float deltaTime) {
	Vector3& position = root_.transform.translation_;

	position += forward_ * (speed_ * deltaTime);

	// 動ける範囲から、出ないようにする
	position.x = std::clamp(position.x, -FieldConfig::kHalfSize, FieldConfig::kHalfSize);
	position.z = std::clamp(position.z, -FieldConfig::kHalfSize, FieldConfig::kHalfSize);
}

void Player::UpdateTilt(float deltaTime, float turnInput) {
	// 目指す傾き: 曲がる側へ。速いほど大きく
	// rotation_.z がプラスだと右側が上がるので、右に曲がるとき(turnInput = +1)は、マイナスにする
	const float speedRate = std::abs(speed_)/PlayerConfig::kMaxSpeed;
	const float targetTilt = -turnInput * PlayerConfig::kMaxTilt * speedRate;

	// 目指す傾きへ、なめらかに近づける(1フレームで、残りの差の一部だけ進む)
	const float t = (std::min)(PlayerConfig::kTiltResponse * deltaTime, 1.0f);
	tilt_ += (targetTilt - tilt_) * t;

	model_.transform.rotation_.z = tilt_;
}

void Player::Aim(const Vector3& aimPoint) {
	// 自分から、狙う点への向き(高さは無視する)
	const Vector3 toAim = GameUtil::Flatten(aimPoint - GetPosition());

	// 狙う点が、自分とほぼ同じ位置のときは、向きが決まらないので、前の向きのままにする
	if (LengthSquared(toAim) < 0.0001f) {
		return;
	}

	aimDirection_ = Normalize(toAim);
}

bool Player::TryFireBubble() {
	// 左クリックを押していて、連射の間隔が過ぎていれば、撃つ
	if (!Input::IsPressMouse(kMouseLeft) || bubbleFireTimer_ > 0.0f) {
		return false;
	}
	bubbleFireTimer_ = PlayerConfig::kBubbleFireInterval;
	return true;
}

bool Player::TryFireNeedle() {
	// 右クリックを押した瞬間で、クールタイムが終わっていれば、撃つ
	if (!Input::IsTriggerMouse(kMouseRight) || needleCooldownTimer_ > 0.0f) {
		return false;
	}
	needleCooldownTimer_ = PlayerConfig::kNeedleCooldown;
	return true;
}

void Player::TakeDamage(int damage) {
	// 無敵の間と、もう倒れているときは、何もしない
	if (invincibleTimer_ > 0.0f || IsDead()) {
		return;
	}

	hp_ -= damage;
	if (hp_ < 0) {
		hp_ = 0;
	}
	invincibleTimer_ = PlayerConfig::kInvincibleTime; // しばらく無敵(触れ続けて、一気にHPが減らないように)
}

Vector3 Player::GetMuzzlePosition() const {
	return GetPosition() + aimDirection_ * PlayerConfig::kMuzzleOffset;
}

Collision::Sphere Player::GetCollider() const {
	return GameUtil::MakeCollider(GetPosition(), PlayerConfig::kRadius);
}

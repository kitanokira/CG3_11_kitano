#include "Player.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include <algorithm>

namespace {
	// マウスのボタン番号(Input::IsPressMouse などに渡す)
	constexpr int32_t kMouseLeft = 0;
	constexpr int32_t kMouseRight = 1;
}

void Player::Initialize(ObjModel* model) {
	object_.SetModel(model);
	object_.transform.translation_ = { 0.0f, 0.0f, 0.0f };
	hp_ = PlayerConfig::kMaxHp;
}

void Player::Update(float deltaTime, const Vector3& aimPoint) {
	Move(deltaTime);
	Aim(aimPoint);

	// タイマーを進める(秒で管理する。フレーム数で数えると、FPSが変わったときに長さが変わってしまう)
	GameUtil::CountDown(bubbleFireTimer_, deltaTime);
	GameUtil::CountDown(needleCooldownTimer_, deltaTime);
	GameUtil::CountDown(invincibleTimer_, deltaTime);

	// 無敵の間は、点滅させる(残り時間 × 回数 を整数にして、偶数のときだけ表示する)
	const bool isBlinkHidden = (static_cast<int>(invincibleTimer_ * PlayerConfig::kBlinkPerSecond) % 2) == 1;
	object_.isVisible = !isBlinkHidden;
}

void Player::Move(float deltaTime) {
	// 押されているキーから、動きたい方向を作る(画面の上 = +Z、右 = +X)
	Vector3 input = { 0.0f, 0.0f, 0.0f };
	if (Input::IsKeyDown(DIK_W) || Input::IsKeyDown(DIK_UP)) { input.z += 1.0f; }
	if (Input::IsKeyDown(DIK_S) || Input::IsKeyDown(DIK_DOWN)) { input.z -= 1.0f; }
	if (Input::IsKeyDown(DIK_D) || Input::IsKeyDown(DIK_RIGHT)) { input.x += 1.0f; }
	if (Input::IsKeyDown(DIK_A) || Input::IsKeyDown(DIK_LEFT)) { input.x -= 1.0f; }

	Vector3& position = object_.transform.translation_;

	// 何か押されていれば、動く(正規化して、ななめ移動が速くならないようにする)
	if (LengthSquared(input) > 0.0f) {
		position += Normalize(input) * (PlayerConfig::kMoveSpeed * deltaTime);
	}

	// 動ける範囲から、出ないようにする
	position.x = std::clamp(position.x, -FieldConfig::kHalfSize, FieldConfig::kHalfSize);
	position.z = std::clamp(position.z, -FieldConfig::kHalfSize, FieldConfig::kHalfSize);
}

void Player::Aim(const Vector3& aimPoint) {
	// 自分から、狙う点への向き(高さは無視する)
	const Vector3 toAim = GameUtil::Flatten(aimPoint - GetPosition());

	// 狙う点が、自分とほぼ同じ位置のときは、向きが決まらないので、前の向きのままにする
	if (LengthSquared(toAim) < 0.0001f) {
		return;
	}

	forward_ = Normalize(toAim);
	object_.transform.rotation_.y = GameUtil::DirectionToYaw(forward_);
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
	return GetPosition() + forward_ * PlayerConfig::kMuzzleOffset;
}

Collision::Sphere Player::GetCollider() const {
	return GameUtil::MakeCollider(GetPosition(), PlayerConfig::kRadius);
}

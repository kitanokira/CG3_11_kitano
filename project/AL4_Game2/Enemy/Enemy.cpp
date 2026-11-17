#include "Enemy.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"

Enemy::Enemy(ObjModel* model) : object_(model) {
	object_.isVisible = false; // 出現するまでは、隠しておく

	const float scale = EnemyConfig::kScale;
	object_.transform.scale_ = { scale, scale, scale };
}

void Enemy::Spawn(const Vector3& position) {
	object_.transform.translation_ = { position.x, EnemyConfig::kSwimHeight, position.z };
	state_ = State::Moving;
	hp_ = EnemyConfig::kMaxHp;
	isActive_ = true;
	object_.isVisible = true;
}

void Enemy::Update(float deltaTime, const Vector3& playerPosition) {
	if (!isActive_) {
		return;
	}

	// 捕獲中は、移動も攻撃もしない。泡の中で、くるくる回るだけ(もがいている演出)
	if (state_ == State::Captured) {
		object_.transform.rotation_.y += EnemyConfig::kCapturedSpinSpeed * deltaTime;
		return;
	}

	// 移動中: プレイヤーへの向きを求めて、その方向へ進む
	const Vector3 toPlayer = GameUtil::Flatten(playerPosition - GetPosition());
	if (LengthSquared(toPlayer) < 0.0001f) {
		return; // ほぼ同じ位置にいるときは、向きが決まらないので、動かない
	}
	const Vector3 direction = Normalize(toPlayer);
	object_.transform.translation_ += direction * (EnemyConfig::kMoveSpeed * deltaTime);
	object_.transform.rotation_.y = GameUtil::DirectionToYaw(direction); // 進む向きを向く
}

void Enemy::OnCaptured() {
	state_ = State::Captured;
	object_.transform.translation_.y = BubbleConfig::kFloatHeight; // 泡ごと、水面から少し浮く
}

void Enemy::OnReleased() {
	state_ = State::Moving;
	object_.transform.translation_.y = EnemyConfig::kSwimHeight; // 水面に戻る
}

bool Enemy::TakeDamage(float damage) {
	if (!isActive_) {
		return false;
	}

	hp_ -= damage;
	if (hp_ > 0.0f) {
		return false; // まだ生きている
	}

	// 倒された: 非表示にして、「空き」に戻す(次の出現で、使い回される)
	isActive_ = false;
	object_.isVisible = false;
	return true;
}

Collision::Sphere Enemy::GetCollider() const {
	return GameUtil::MakeCollider(GetPosition(), EnemyConfig::kRadius);
}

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

	switch (state_) {
	case Enemy::State::Moving:
	{
		// 移動中: プレイヤーへの向きを求めて、その方向へ進む
		const Vector3 toPlayer = GameUtil::Flatten(playerPosition - GetPosition());
		if (LengthSquared(toPlayer) < 0.0001f) {
			return; // ほぼ同じ位置にいるときは、向きが決まらないので、動かない
		}
		const Vector3 direction = Normalize(toPlayer);
		object_.transform.translation_ += direction * (EnemyConfig::kMoveSpeed * deltaTime);
		object_.transform.rotation_.y = GameUtil::DirectionToYaw(direction); // 進む向きを向く
	}
	break;
	case Enemy::State::Captured:
	{
		// 捕獲中は、移動も攻撃もしない。泡の中で、くるくる回るだけ(もがいている演出)
		object_.transform.rotation_.y += EnemyConfig::kCapturedSpinSpeed * deltaTime;
	}
	break;
	case Enemy::State::KnockedBack:
		UpdateKnockBack(deltaTime);
	break;
	default:
		break;
	}
}

void Enemy::UpdateKnockBack(const float deltaTime) {
	GameUtil::CountDown(knockBackTimer_,deltaTime);

	//1~0の残り時間の割合
	const float ration = knockBackTimer_ / EnemyConfig::knockBackTime;
	object_.transform.translation_ += knockBackVelocity_ * (ration * deltaTime);

	//時間終了　また追いかける。
	if (knockBackTimer_ <= 0.0f) {
		knockBackVelocity_ = { 0.0f, 0.0f, 0.0f };
		state_ = State::Moving;
	}
}

void Enemy::OnCaptured() {
	state_ = State::Captured;
	object_.transform.translation_.y = BubbleConfig::kFloatHeight; // 泡ごと、水面から少し浮く
}

void Enemy::OnReleased() {
	state_ = State::Moving;
	object_.transform.translation_.y = EnemyConfig::kSwimHeight; // 水面に戻る
}

void Enemy::OnHitPlayer(const Vector3& playerPosition) {
	if (state_ != State::Moving) {
		return;
	}//通常状態以外は無視


	const Vector3 away = GameUtil::Flatten(GetPosition() - playerPosition);   // プレイヤーから離れる向き

	if (LengthSquared(away) < 0.0001f) {
		return; //向きが決まらないと何も起きない。　0除算対策
	}

	//ノックバック処理
	KnockBack(Normalize(away));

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

void Enemy::KnockBack(const Vector3& direction) {
	state_ = State::KnockedBack;
	knockBackTimer_ = EnemyConfig::knockBackTime;
	knockBackVelocity_ = direction* EnemyConfig::knockBackSpeed;
}

Collision::Sphere Enemy::GetCollider() const {
	return GameUtil::MakeCollider(GetPosition(), EnemyConfig::kRadius);
}

#include "Boss.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"

void Boss::Initialize(ObjModel* model) {
	object_.SetModel(model);
	object_.isVisible = false; // 出現するまでは、隠しておく

	// 通常敵との大きさの差で、ボスだと分かるようにする
	const float scale = BossConfig::kScale;
	object_.transform.scale_ = { scale, scale, scale };

	// ボスだけの Material を作って、サメらしい青灰色にする(魚のモデル自身の色は、変えない)
	Material& material = object_.CreateOwnMaterial();
	material.SetColor({ 0.45f, 0.55f, 0.65f, 1.0f });
}

void Boss::Appear(const Vector3& position) {
	object_.transform.translation_ = { position.x, EnemyConfig::kSwimHeight, position.z };
	hp_ = BossConfig::kMaxHp;
	isActive_ = true;
	isDefeated_ = false;
	object_.isVisible = true;
}

void Boss::Update(float deltaTime, const Vector3& playerPosition) {
	if (!isActive_) {
		return;
	}

	// 今は、プレイヤーを追いかけるだけ(攻撃のAIは、ここに足していく)
	const Vector3 toPlayer = GameUtil::Flatten(playerPosition - object_.transform.translation_);
	if (LengthSquared(toPlayer) < 0.0001f) {
		return; // ほぼ同じ位置にいるときは、向きが決まらないので、動かない
	}
	const Vector3 direction = Normalize(toPlayer);
	object_.transform.translation_ += direction * (BossConfig::kMoveSpeed * deltaTime);
	object_.transform.rotation_.y = GameUtil::DirectionToYaw(direction); // 進む向きを向く
}

void Boss::TakeDamage(float damage) {
	if (!isActive_) {
		return;
	}

	hp_ -= damage;
	if (hp_ > 0.0f) {
		return; // まだ生きている
	}

	// 倒された
	hp_ = 0.0f;
	isActive_ = false;
	isDefeated_ = true;
	object_.isVisible = false;
}

Collision::Sphere Boss::GetCollider() const {
	return GameUtil::MakeCollider(object_.transform.translation_, BossConfig::kRadius);
}

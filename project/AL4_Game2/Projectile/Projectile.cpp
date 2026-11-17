#include "Projectile.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"

Projectile::Projectile(ObjModel* model, const Settings& settings)
	: object_(model), settings_(settings) {
	object_.isVisible = false; // 撃たれるまでは、隠しておく
}

void Projectile::Fire(const Vector3& position, const Vector3& direction) {
	object_.transform.translation_ = { position.x, FieldConfig::kShotHeight, position.z };
	object_.transform.rotation_.y = GameUtil::DirectionToYaw(direction); // 飛ぶ向きを向かせる
	velocity_ = GameUtil::Flatten(direction) * settings_.speed;
	lifeTimer_ = settings_.lifeTime;
	isActive_ = true;
	object_.isVisible = true;
}

void Projectile::Update(float deltaTime) {
	if (!isActive_) {
		return;
	}

	// まっすぐ進む
	object_.transform.translation_ += velocity_ * deltaTime;

	// 寿命が来たら、消える
	GameUtil::CountDown(lifeTimer_, deltaTime);
	if (lifeTimer_ <= 0.0f) {
		Deactivate();
	}
}

void Projectile::Deactivate() {
	isActive_ = false;
	object_.isVisible = false;
}

Collision::Sphere Projectile::GetCollider() const {
	return GameUtil::MakeCollider(object_.transform.translation_, settings_.radius);
}

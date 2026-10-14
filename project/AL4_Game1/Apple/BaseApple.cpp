#include "BaseApple.h"

BaseApple::BaseApple(ObjModel* model, const Vector3& startPosition) {
	object_ = std::make_unique<Object3D>(model);
	object_->transform.translation_ = startPosition;
	// 仮のモデル(スザンヌ)は、おおよそ半径1の大きさなので、当たり判定の半径に合わせて小さくする
	object_->transform.scale_ = { radius_, radius_, radius_ };
}

void BaseApple::Update(float deltaTime) {
	object_->transform.translation_.y -= fallSpeed_ * deltaTime;
}

bool BaseApple::HasLanded() const {
	return object_->GetWorldPosition().y - radius_ <= GameConfig::kGroundY;
}

Collision::Sphere BaseApple::GetSphere() const {
	return { object_->GetWorldPosition(), radius_ };
}

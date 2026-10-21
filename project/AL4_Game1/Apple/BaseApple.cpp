#include "BaseApple.h"
#include"../Angle/Angle.h"

BaseApple::BaseApple(ObjModel* model, const Vector3& startPosition) {
	object_ = std::make_unique<Object3D>(model);
	object_->transform.translation_ = startPosition;
	baseScale_ = radius_ / 0.75f;                                 //完成サイズを覚えておく
	object_->transform.scale_ = { 0.0f, 0.0f, 0.0f };     //最初は見えない(ここから大きくなる)
	ChangePhase(Phase::kGrow);
}

void BaseApple::Update(float deltaTime) {
	switch (phase_) {
	case Phase::kGrow: {
		phaseTimer_.Update(deltaTime);
		const float s = baseScale_ * phaseTimer_.GetProgress();   // 0 → baseScale_
		object_->transform.scale_ = { s, s, s };
		if (phaseTimer_.IsFinished()) {
			ChangePhase(Phase::kShake);
		}
		break;
	}
	case Phase::kShake: {
		phaseTimer_.Update(deltaTime);
		const float progress = phaseTimer_.GetProgress();
		// 進むほど大きく揺れる。往復の回数が整数なので、終わりでは sin が0に戻る
		object_->transform.rotation_.z =
			std::sin(progress * AppleConfig::kShakeCount * 2.0f * MyMath::kPi) * DegToRad(AppleConfig::kShakeAngle) * progress;
		if (phaseTimer_.IsFinished()) {
			object_->transform.rotation_.z = 0.0f;
			ChangePhase(Phase::kFall);
		}
		break;
	}
	case Phase::kFall:
		object_->transform.translation_.y -= fallSpeed_ * deltaTime;   // 今までの落下
		break;
	case Phase::kBounce:
		velocity_.y -= AppleConfig::kBounceGravity * deltaTime;
		object_->transform.translation_.x += velocity_.x * deltaTime;
		object_->transform.translation_.y += velocity_.y * deltaTime;
		break;
	}
}

bool BaseApple::HasLanded() const {
	return object_->GetWorldPosition().y - radius_ <= GameConfig::kGroundY;
}

Collision::Sphere BaseApple::GetSphere() const {
	return { object_->GetWorldPosition(), radius_ };
}

void BaseApple::Bounce(const Vector3& fromPosition) {
	const float direction = (object_->GetWorldPosition().x >= fromPosition.x) ? 1.0f : -1.0f;   // 相手の反対側へ
	velocity_ = { direction * AppleConfig::kBounceSpeedX, AppleConfig::kBounceSpeedY, 0.0f };
	ChangePhase(Phase::kBounce);
}

void BaseApple::ChangePhase(Phase next) {
	phase_ = next;
	switch (next) {
	case Phase::kGrow:  phaseTimer_.Start(AppleConfig::kGrowTime);  break;
	case Phase::kShake: phaseTimer_.Start(AppleConfig::kShakeTime); break;
	case Phase::kFall:  break;   // タイマーは使わない
	case Phase::kBounce: break;
	}
}

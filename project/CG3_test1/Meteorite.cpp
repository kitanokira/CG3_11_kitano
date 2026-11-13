#include "Meteorite.h"

Meteorite::Meteorite(ObjModel* model, const std::string& trailGroupName)
	: object_(model),
	// 軌跡のエミッター(位置は毎フレーム書き換える。間隔は使わず、Updateで毎フレーム Emit する)
	trail_(trailGroupName, Transform{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }, 1, 0.0f) {
	// 出現するまでは、見えないようにしておく
	object_.isVisible = false;
}

void Meteorite::Spawn(const Vector3& position, const Vector3& velocity) {
	object_.transform.translation_ = position;
	velocity_ = velocity;
	isActive_ = true;
	object_.isVisible = true;
}

void Meteorite::Update(float deltaTime, uint32_t trailCountPerFrame) {
	if (!isActive_) {
		return;
	}

	// 速度の向きへ進む(速度は、管理クラスが「下向き」になるように決めている)
	Vector3& position = object_.transform.translation_;
	position += velocity_ * deltaTime;

	// 毎フレーム、今の位置に軌跡の粒を出す
	if (trailCountPerFrame > 0) {
		trail_.transform.translate = position;
		trail_.count = trailCountPerFrame;
		trail_.Emit();
	}

	// y = 0 に着いたら、着地(段階2で、ここから破壊演出を始める)
	if (position.y <= 0.0f) {
		isActive_ = false;
		object_.isVisible = false;
	}
}

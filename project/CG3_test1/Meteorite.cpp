#include "Meteorite.h"

namespace {
	// エミッターの初期の Transform(位置は、出すときに書き換える)
	const Transform kEmitterTransform{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
}

Meteorite::Meteorite(ObjModel* model)
	: object_(model),
	// エミッターは、間隔(frequency)を使わず、Emit() で出したいときに出す
	trail_(kTrailGroupName, kEmitterTransform, 1, 0.0f),
	splashDrop_(kSplashDropGroupName, kEmitterTransform, 1, 0.0f),
	splashMist_(kSplashMistGroupName, kEmitterTransform, 1, 0.0f) {
	// 出現するまでは、見えないようにしておく
	object_.isVisible = false;
}

void Meteorite::Spawn(const Vector3& position, const Vector3& velocity) {
	object_.transform.translation_ = position;
	velocity_ = velocity;
	isActive_ = true;
	object_.isVisible = true;
}

void Meteorite::Update(float deltaTime, const EmitCounts& counts) {
	if (!isActive_) {
		return;
	}

	// 速度の向きへ進む(速度は、管理クラスが「下向き」になるように決めている)
	Vector3& position = object_.transform.translation_;
	position += velocity_ * deltaTime;

	// y = 0 を通り過ぎたら、着地
	if (position.y <= 0.0f) {
		Land(counts);
		return;
	}

	// 毎フレーム、今の位置に軌跡の粒を出す
	if (counts.trailPerFrame > 0) {
		trail_.transform.translate = position;
		trail_.count = counts.trailPerFrame;
		trail_.Emit();
	}
}

void Meteorite::Land(const EmitCounts& counts) {
	// 1フレームで進む間に、y = 0 を少し通り過ぎている。速度から、ちょうど y = 0 を横切った点まで戻す
	// (velocity_.y はマイナス、position.y は 0 以下なので、back は 0 以上 = 戻る時間)
	const Vector3& position = object_.transform.translation_;
	const float back = (velocity_.y < 0.0f) ? position.y / velocity_.y : 0.0f;   // 0 で割らないように
	Vector3 landing = position - velocity_ * back;
	landing.y = 0.0f;   // 計算の誤差を消す

	// 水しぶき(水滴と霧)を、着地点から1回だけ出す
	if (counts.splashDrop > 0) {
		splashDrop_.transform.translate = landing;
		splashDrop_.count = counts.splashDrop;
		splashDrop_.Emit();
	}
	if (counts.splashMist > 0) {
		splashMist_.transform.translate = landing;
		splashMist_.count = counts.splashMist;
		splashMist_.Emit();
	}

	isActive_ = false;
	object_.isVisible = false;
}

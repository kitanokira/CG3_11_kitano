#include "Explosion.h"
#include "../GameConfig.h"

Explosion::Explosion(ObjModel* model) : object_(model) {
	object_.isVisible = false; // 爆発するまでは、隠しておく

	// 1つずつ、濃さ(α)を変えたいので、この演出だけの Material を作る
	Material& material = object_.CreateOwnMaterial();
	material.SetLightingMode(LightingMode::None); // 光の影響を受けない(どこから見ても、同じ明るさ)
}

void Explosion::Start(const Vector3& position, float radius) {
	object_.transform.translation_ = position;
	radius_ = radius;
	timer_ = 0.0f;
	isActive_ = true;
	object_.isVisible = true;
	Update(0.0f); // 最初の大きさと濃さを、すぐに反映する
}

void Explosion::Update(float deltaTime) {
	if (!isActive_) {
		return;
	}

	timer_ += deltaTime;

	// 進み具合(0 = 始まり、1 = 終わり)
	const float progress = timer_ / EffectConfig::kExplosionTime;
	if (progress >= 1.0f) {
		// 終わり: 非表示にして、「空き」に戻す
		isActive_ = false;
		object_.isVisible = false;
		return;
	}

	// だんだん大きく(爆発の範囲まで)、だんだん透明にする
	// 大きさ0から始めると、行列の逆行列が計算できないので、最初から少し大きさを持たせる
	const float startRate = EffectConfig::kExplosionStartScale;
	const float scale = radius_ * (startRate + (1.0f - startRate) * progress);
	object_.transform.scale_ = { scale, scale, scale };
	const float alpha = EffectConfig::kExplosionStartAlpha * (1.0f - progress);
	object_.GetMaterial()->SetColor({ 1.0f, 1.0f, 1.0f, alpha });
}

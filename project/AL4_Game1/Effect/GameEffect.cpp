#include"GameEffect.h"
#include"../Color.h"

namespace {
	// パーティクルのグループの名前(Emit で、どのグループに出すかを指定するために使う)
	constexpr const char* kDustGroup = "dust";
	constexpr const char* kSparkleGroup = "sparkle";

	const Vector4 kDustColor = ColorToVector4(0xA9A9A9FF);
	// 金色(金リンゴのキラキラ)
	const Vector4 kGoldColor = ColorToVector4(0xFFD700FF);
}

void GameEffects::Initialize() {
	auto* particle = ParticleManager::GetInstance();
	particle->CreateParticleGroup(kDustGroup, "AL4_Game1/Resources/2D/dust.png");
	particle->CreateParticleGroup(kSparkleGroup, "AL4_Game1/Resources/2D/sparkle.png");
}

void GameEffects::SpawnDust(const Vector3& footPosition) {
	ParticleManager::EmitParams params;

	params.scaleMin = 0.3f;                                // 大きさ
	params.scaleMax = 0.5f;
	params.lifeMin = 0.3f;                                 // 寿命
	params.lifeMax = 0.5f;
	params.offsetMin = { -0.3f, 0.0f, -0.3f };             // 発生位置のずれ(足元の、まわり)
	params.offsetMax = { 0.3f, 0.1f, 0.3f };
	params.velocityMin = { -0.3f, 0.5f, -0.3f };           // 最初の速度(上へ、少し浮く)
	params.velocityMax = { 0.3f, 1.0f, 0.3f };
	params.randomColor = false;
	params.color = kDustColor; 
	params.endScaleRatio = 1.0f;

	ParticleManager::GetInstance()->Emit(kDustGroup, footPosition, 2, params);
}

void GameEffects::SpawnGoldTrail(const Vector3& applePosition) {
	ParticleManager::EmitParams params;

	params.scaleMin = 0.45f;
	params.scaleMax = 0.6f;
	params.lifeMin = 0.4f;
	params.lifeMax = 0.7f;
	params.offsetMin = { -0.3f, 0.3f, -0.3f };            // リンゴのまわりに、ふわっと散らす
	params.offsetMax = { 0.3f, 0.3f, 0.3f };
	params.velocityMin = { -0.3f, -0.3f, -0.3f };          // ほとんど動かない
	params.velocityMax = { 0.3f, 0.3f, 0.3f };
	params.randomColor = false;
	params.color = kGoldColor;
	params.endScaleRatio = 0.0f;

	ParticleManager::GetInstance()->Emit(kSparkleGroup, applePosition, 1, params);
}
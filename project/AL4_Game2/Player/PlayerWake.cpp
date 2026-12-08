#include "PlayerWake.h"
#include"PlayerConfig.h"

namespace {
	void CreateSplashesParticle() {

	}
}

void PlayerWake::Initialize() {

	using namespace PlayerConfig::Splashes;
	ParticleManager* particleManager = ParticleManager::GetInstance();
	particleManager->CreateParticleGroup(kParticleGroup, GetEngineResourcePath(kTexture), kMaxParticles);

	auto& settings = particleManager->GetSettings(kParticleGroup);
	settings.spawnRange = kSpawnRange;
	settings.useRadialVelocity = true;
	settings.radialSpeedMin = kRadialSpeedMin;
	settings.radialSpeedMax = kRadialSpeedMax;
	settings.velocityMin = { 0.0f,kUpSpeedMin,0.0f };// x・z は円形の計算で決まるので使われない
	settings.velocityMax = { 0.0f, kUpSpeedMax, 0.0f };
	settings.gravity = { 0.0f, kGravity, 0.0f };
	settings.lifeTimeMin = kLifeTimeMin;
	settings.lifeTimeMax = kLifeTimeMax;
	settings.startSize = kStartSize;
	settings.endSize = kEndSize;
	settings.useRandomColor = false;   // 下の色を使う
	settings.startColor = kStartColor;
	settings.endColor = kEndColor;
	settings.blendMode = kBlendModeNormal;
}

void PlayerWake::Update(float deltaTime, const Vector3& position, const Vector3& forward, float speed) {
	using namespace PlayerConfig::Splashes;

	//遅い時、後ろに下がっている時はださない
	if (speed <= kMinSpeedToEmit) {
		emitTimer_ = 0.0f;
		return;
	}

	emitTimer_ += deltaTime;
	if (emitTimer_ <= kEmitInterval) {
		return;
	}
	emitTimer_ -= kEmitInterval;

	// 出す数を、速さに合わせる
	const float speedRate = std::clamp(speed / PlayerConfig::kMaxSpeed, 0.0f, 1.0f);// 速さの割合 = 今の速さ ÷ 最高速
	const uint32_t count = (std::max)(1u, static_cast<uint32_t>(std::round(kCountAtMaxSpeed * speedRate)));// 数 = 最高速のときの数 × 割合。最低でも1個
	//1u= 符号なしの１

	Vector3 emitPosition = position - forward * kOffsetBack;//プレイヤーからoffswet分後ろ
	emitPosition.y = kOffsetY;

	ParticleManager::GetInstance()->Emit(kParticleGroup, emitPosition, count);
}

void PlayerWake::Finalize() {
	ParticleManager::GetInstance()->RemoveParticleGroup(PlayerConfig::Splashes::kParticleGroup);
}
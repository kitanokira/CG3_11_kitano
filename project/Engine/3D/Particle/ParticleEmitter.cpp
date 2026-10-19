#include "ParticleEmitter.h"
#include "ParticleManager.h"

ParticleEmitter::ParticleEmitter(const std::string& name, const Transform& transform, uint32_t count, float frequency)
	: transform(transform), count(count), frequency(frequency), name_(name) {
}

void ParticleEmitter::Update(float deltaTime) {
	frequencyTime_ += deltaTime;
	if (frequency <= frequencyTime_) {
		Emit();
		frequencyTime_ -= frequency;   // 余計に過ぎた時間も、次の周期に持ち越す
	}
}

void ParticleEmitter::Emit() {
	ParticleManager::GetInstance()->Emit(name_, transform.translate, count);
}
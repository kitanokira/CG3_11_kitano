#include "Random.h"
#include <utility>

// static メンバの実体
std::mt19937 Random::engine_;

void Random::Initialize() {
	// random_device は種を1つもらうためだけに使う
	engine_.seed(std::random_device{}());
}

void Random::SetSeed(uint32_t seed) {
	engine_.seed(seed);
}

float Random::Range(float min, float max) {
	// 逆に渡されても動くようにする(uniform_real_distributionは、min <= max が前提)
	if (min > max) {
		std::swap(min, max);
	}
	// distributionは「範囲の設定」だけを持つ軽い物なので、毎回作ってよい
	std::uniform_real_distribution<float> distribution(min, max);
	return distribution(engine_);
}

int Random::RangeInt(int min, int max) {
	if (min > max) {
		std::swap(min, max);
	}
	std::uniform_int_distribution<int> distribution(min, max);
	return distribution(engine_);
}

Vector3 Random::RangeVector3(const Vector3& min, const Vector3& max) {
	// 成分ごとに別の乱数を引く(同じ値を3回使うと、斜めの線上にしか出ない)
	return { Range(min.x, max.x), Range(min.y, max.y), Range(min.z, max.z) };
}
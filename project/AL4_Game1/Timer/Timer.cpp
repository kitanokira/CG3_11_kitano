#include "Timer.h"
#include <algorithm>

void Timer::Start(float duration) {
	duration_ = duration;
	elapsed_ = 0.0f;
}

void Timer::Update(float deltaTime) {
	// duration_ を超えないように止める(残り時間が、マイナスにならないように)
	elapsed_ = std::min(elapsed_ + deltaTime, duration_);
}

bool Timer::IsFinished() const {
	return elapsed_ >= duration_;
}

float Timer::GetRemaining() const {
	return duration_ - elapsed_;
}

float Timer::GetProgress() const {
	return (duration_ > 0.0f) ? (elapsed_ / duration_) : 1.0f;
}
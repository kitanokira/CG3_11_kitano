#pragma once
#include <numbers>

// 定数としてまとめ
namespace MyMath {
	constexpr float kPi = std::numbers::pi_v<float>;
	constexpr float kHalfPi = kPi / 2.0f;
} // namespace MyMath

// 度数（degree）で書ける
constexpr float DegToRad(float degree) {
	return degree * std::numbers::pi_v<float> / 180.0f;
}
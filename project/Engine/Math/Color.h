#pragma once
#include "Vector.h"
#include <cstdint>

// 0xRRGGBBAA 形式のカラーコードから Vector4(0.0~1.0) に変換
inline Vector4 ColorCodeToVector4(uint32_t colorCode) {
	float r = static_cast<float>((colorCode >> 24) & 0xFF) / 255.0f;
	float g = static_cast<float>((colorCode >> 16) & 0xFF) / 255.0f;
	float b = static_cast<float>((colorCode >> 8) & 0xFF) / 255.0f;
	float a = static_cast<float>(colorCode & 0xFF) / 255.0f;
	return { r, g, b, a };
}
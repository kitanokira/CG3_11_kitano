#pragma once
#include<Engine.h>
#include"Angle/Angle.h"
#include <cmath>

// Novice形式の色(0xRRGGBBAA) を PrimitiveDrawer用の Vector4(RGBA 0.0〜1.0) に変換
inline Vector4 ColorToVector4(uint32_t color) {
	float r = static_cast<float>((color >> 24) & 0xFF) / 255.0f;
	float g = static_cast<float>((color >> 16) & 0xFF) / 255.0f;
	float b = static_cast<float>((color >> 8) & 0xFF) / 255.0f;
	float a = static_cast<float>(color & 0xFF) / 255.0f;
	return { r, g, b, a };
}

// ==============================================================
// GetGamingColor
// --------------------------------------------------------------
// いわゆる"ゲーミング"風に色がグルグル変化するレインボーカラーを作る。
// (sin波を120度ずつずらしてR・G・Bを作る)
// t     : 位相(ラジアン)。経過フレーム数でもスコアでも、増え続ける値を渡せば色が変化していく。
//         (Noviceの元コードでは frameCount * 0.02f がこのtに相当していた)
// alpha : 透明度(0.0〜1.0)。デフォルトは不透明(1.0f)
// ==============================================================
inline Vector4 GetGamingColor(float t, float alpha = 1.0f) {
	// 3色(R, G, B)を120度(2π/3)ずつずらして、同じsin波から作る
	// → 3つの波が均等にずれるので、自然な虹のグラデーションになる
	constexpr float kPhase = 2.0f * MyMath::kPi / 3.0f;

	float r = sinf(t + kPhase * 0.0f) * 0.5f + 0.5f;
	float g = sinf(t + kPhase * 1.0f) * 0.5f + 0.5f;
	float b = sinf(t + kPhase * 2.0f) * 0.5f + 0.5f;

	return { r, g, b, alpha };
}

// ==============================================================
// GetGamingColorForRatio
// --------------------------------------------------------------
// 「0.0〜1.0の割合」を渡すだけでゲーミングカラーを作れる便利版。
// ratio01 : 0.0〜1.0の割合(範囲外の値を渡しても自動でクランプされるので安全)
// cycles  : ratio01が0→1に進む間に、虹を何周させるか(大きいほど激しく変化する)
// alpha   : 透明度(0.0〜1.0)。デフォルトは不透明。
// ==============================================================
inline Vector4 GetGamingColorForRatio(float ratio01, float cycles = 3.0f, float alpha = 1.0f) {
	if (ratio01 < 0.0f) {
		ratio01 = 0.0f;
	}
	if (ratio01 > 1.0f) {
		ratio01 = 1.0f;
	}

	float t = ratio01 * cycles * 2.0f * MyMath::kPi;
	return GetGamingColor(t, alpha);
}


// ==============================================================
// GetGamingColorWithFixedEnd
// --------------------------------------------------------------
// GetGamingColorForRatio()と同じくグルグル色が変わるが、
// ratio01がfinalBlendStart以降に入ると、targetColorへ滑らかにブレンドしていき、
// ratio01 = 1.0でちょうどtargetColorに一致するようにする。
// ratio01         : 0.0〜1.0の割合
// targetColor     : ratio01 = 1.0の時に必ずこの色になる(自分で自由に決められる)
// cycles          : finalBlendStartまでの間に虹を何周させるか
// finalBlendStart : この割合(0.0〜1.0)を超えたら、targetColorへのブレンドを始める(1.0を100％)
// alpha           : 透明度(0.0〜1.0)
// ==============================================================
inline Vector4 GetGamingColorWithFixedEnd(float ratio01, const Vector4& targetColor, float cycles = 3.0f, float finalBlendStart = 0.85f, float alpha = 1.0f) {
	if (ratio01 < 0.0f) {
		ratio01 = 0.0f;
	}
	if (ratio01 > 1.0f) {
		ratio01 = 1.0f;
	}

	// ブレンド区間に入るまでは、今まで通りのゲーミングカラーをそのまま返す
	if (ratio01 < finalBlendStart) {
		return GetGamingColorForRatio(ratio01, cycles, alpha);
	}

	// ブレンド区間(finalBlendStart〜1.0)の中で、今どのくらい進んだか(0.0〜1.0)を求める
	float blendT = (ratio01 - finalBlendStart) / (1.0f - finalBlendStart);

	// その時点のゲーミングカラーを求めてから、targetColorへ線形補間(lerp)する
	Vector4 gamingColor = GetGamingColorForRatio(ratio01, cycles, alpha);

	return {
		gamingColor.x + (targetColor.x - gamingColor.x) * blendT,
		gamingColor.y + (targetColor.y - gamingColor.y) * blendT,
		gamingColor.z + (targetColor.z - gamingColor.z) * blendT,
		gamingColor.w + (targetColor.w - gamingColor.w) * blendT,
	};
}

#include "TitleBubbles.h"
#include <cmath>
#include <numbers>

namespace {
	// a から b へ、t の割合だけ進んだ値
	// - 例: Lerp(40, 120, 0) = 40、Lerp(40, 120, 1) = 120、Lerp(40, 120, 0.5) = 80
	float Lerp(float a, float b, float t) {
		return a + (b - a) * t;
	}
}

void TitleBubbles::Initialize(uint32_t texture) {
	for (Bubble& bubble : bubbles_) {
		// アンカー (0.5, 0.5) = 位置が泡の真ん中。位置は Update で毎フレーム決めるので、ここでは (0, 0)
		bubble.sprite = Sprite::Create(texture, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });
		Respawn(bubble);

		// 最初だけ、y を画面の中のどこかにする
		// - 全部を画面の下から出すと、始めの数秒、画面に泡が1つもない
		bubble.y = Random::Range(0.0f, UiConfig::kScreenHeight);
	}
}

void TitleBubbles::Update(float deltaTime) {
	for (Bubble& bubble : bubbles_) {
		// 上へ動かす
		// - 画面の座標は下向きが + なので、上げるときは引く
		// - 例: speed 60、deltaTime 1/60 秒 → 1フレームで 1 ピクセル上がる
		bubble.y -= bubble.speed * deltaTime;

		// 画面の上へ出きったら(泡の下の端 = y + 半径 が 0 より上)、下へ戻す
		// - 画面の下の端のすぐ外(画面の高さ + 半径)から、また上がり始める
		const float radius = bubble.size * 0.5f;
		if (bubble.y + radius < 0.0f) {
			Respawn(bubble);
			bubble.y = UiConfig::kScreenHeight + bubble.size * 0.5f;
		}

		// 左右にゆらす
		// - sin は -1 ～ 1 を行き来するので、× ゆれ幅 で、-12 ～ +12 ピクセルを行き来する
		bubble.swayAngle += bubble.swaySpeed * deltaTime;
		const float x = bubble.baseX + std::sin(bubble.swayAngle) * TitleBubbleConfig::kSwayWidth;

		bubble.sprite->SetPosition({ x, bubble.y });
	}
}

void TitleBubbles::Draw() {
	for (Bubble& bubble : bubbles_) {
		bubble.sprite->Draw();
	}
}

void TitleBubbles::Respawn(Bubble& bubble) {
	using namespace TitleBubbleConfig;

	// 大きさの割合(0 = いちばん小さい、1 = いちばん大きい)を1つ選び、大きさ・速さ・濃さを全部これで決める
	// - 大きい泡ほど速く濃い(手前にある感じ)、小さい泡ほど遅く薄い(奥にある感じ)
	const float t = Random::Range(0.0f, 1.0f);

	// 画面での大きさ = 画像の大きさ × kScale × 大きさの倍率
	// - 例: 128 × 0.5 × 0.3 ≒ 19 ピクセル(いちばん小さい)、128 × 0.5 × 1.0 = 64 ピクセル(いちばん大きい)
	const float textureWidth = bubble.sprite->GetTextureOriginalSize().x;
	bubble.size = textureWidth * UiConfig::kScale * Lerp(kMinScale, kMaxScale, t);
	bubble.speed = Lerp(kMinSpeed, kMaxSpeed, t);
	const float alpha = Lerp(kMinAlpha, kMaxAlpha, t);

	// 横の位置とゆれは、大きさとは関係なく選ぶ
	// - ゆれの角度を泡ごとにずらして、全部がそろって左右に動かないようにする
	bubble.baseX = Random::Range(0.0f, UiConfig::kScreenWidth);
	bubble.swaySpeed = Random::Range(kMinSwaySpeed, kMaxSwaySpeed);
	bubble.swayAngle = Random::Range(0.0f, 2.0f * std::numbers::pi_v<float>);

	bubble.sprite->SetSize({ bubble.size, bubble.size });
	bubble.sprite->SetColor({ 1.0f, 1.0f, 1.0f, alpha });
}

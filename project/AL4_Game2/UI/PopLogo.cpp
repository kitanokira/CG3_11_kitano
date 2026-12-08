#include "PopLogo.h"
#include "../GameConfig.h"
#include <algorithm>

void PopLogo::Initialize(uint32_t texture, const Vector2& position, float delay, float popTime) {
	delay_ = delay;
	popTime_ = popTime;
	timer_ = 0.0f;

	// アンカー (0.5, 0.5) = 位置が画像の真ん中。大きさを変えると、真ん中から大きくなる
	sprite_ = Sprite::Create(texture, position, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });

	// 止まったときの大きさ = 画像の元の大きさ × kScale(例: 1600 × 400 → 800 × 200)
	const Vector2 originalSize = sprite_->GetTextureOriginalSize();
	size_ = { originalSize.x * UiConfig::kScale, originalSize.y * UiConfig::kScale };

	// 最初は大きさ 0(見えない)
	sprite_->SetSize({ 0.0f, 0.0f });
}

void PopLogo::Update(float deltaTime) {
	timer_ += deltaTime;

	// 弾む時間のうち、どれだけ進んだか(0 → 1)
	// - 待っている間はマイナスになるので、0 で止める。弾み終わったら 1 で止める
	// - 例: 待つ 0.5秒・弾む 0.5秒で、経過 0.75秒 → (0.75 - 0.5) ÷ 0.5 = 0.5
	const float t = std::clamp((timer_ - delay_) / popTime_, 0.0f, 1.0f);

	// 弾む大きさ(easeOutBack という、よく使われる式)
	// - 0 から始まり、1 を少し超えて(約 1.1 倍)、1 に戻って止まる
	//   例: t = 0 → 0、t = 0.6 → 約 1.09、t = 1 → 1
	const float c1 = 1.70158f;   // 行き過ぎる量(大きくすると、大きく行き過ぎる)
	const float c3 = c1 + 1.0f;
	const float u = t - 1.0f;
	const float scale = 1.0f + c3 * u * u * u + c1 * u * u;

	// 画面での大きさ = 止まったときの大きさ × 弾む大きさ
	sprite_->SetSize({ size_.x * scale, size_.y * scale });
}

void PopLogo::Draw() {
	sprite_->Draw();
}

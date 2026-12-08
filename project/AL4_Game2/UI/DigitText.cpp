#include "DigitText.h"
#include "../GameConfig.h"
#include <algorithm>

void DigitText::Initialize(uint32_t texture, int maxChars) {
	chars_.clear();
	charCount_ = 0;

	for (int i = 0; i < maxChars; i++) {
		// アンカー (0.5, 0.5) = 位置が文字の真ん中。大きさを変えると、真ん中から大きくなる
		auto sprite = Sprite::Create(texture, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });

		// 画像全体ではなく、1マス(56 × 80)だけを切り出して使う
		cellHeight_ = sprite->GetTextureOriginalSize().y;
		sprite->SetTextureSize({ UiConfig::kCounterDigitCellWidth, cellHeight_ });
		chars_.push_back(std::move(sprite));
	}

	// 大きさを、ふだんの大きさにしておく
	Layout({ 0.0f, 0.0f });
}

void DigitText::SetText(const std::string& text) {
	// - (std::min) とかっこで囲むのは、Windows.h の min マクロに置き換えられないようにするため
	charCount_ = (std::min)(static_cast<int>(text.size()), static_cast<int>(chars_.size()));

	for (int i = 0; i < charCount_; i++) {
		// 画像の何マス目か('0'〜'9' → 0〜9、'/' → 10)
		// - '3' - '0' = 3(文字コードは '0' から順に並んでいるので、引き算で数字になる)
		const char c = text[i];
		const int cell = (c == '/') ? 10 : (c - '0');

		// 切り出す場所の左上 = 1マスの幅 × 何マス目か(例: 3 → 56 × 3 = 168)
		chars_[i]->SetTextureLeftTop({ UiConfig::kCounterDigitCellWidth * static_cast<float>(cell), 0.0f });
	}
}

float DigitText::GetWidth(float scale) const {
	return UiConfig::kCounterCharAdvance * static_cast<float>(charCount_) * scale;
}

void DigitText::Layout(const Vector2& leftCenter, float scale) {
	// 1文字の、画面での大きさ = 1マスの大きさ × 表示倍率 × 弾ませる倍率
	// - 例: 56 × 80 のマス、表示倍率 0.5、倍率 1 → 28 × 40
	const Vector2 charSize = {
		UiConfig::kCounterDigitCellWidth * UiConfig::kScale * scale,
		cellHeight_ * UiConfig::kScale * scale
	};
	// 1文字ごとに右へ進む量(倍率に合わせて、すき間も同じ割合で広がる)
	const float advance = UiConfig::kCounterCharAdvance * scale;

	for (int i = 0; i < static_cast<int>(chars_.size()); i++) {
		chars_[i]->SetSize(charSize);
		// 位置: 左端から1文字ずつ進める(アンカーが真ん中なので、半文字ずらす)
		// - 例: 左端 536、進む量 24 の 0 文字目 → 536 + 24 × 0.5 = 548
		chars_[i]->SetPosition({ leftCenter.x + advance * (static_cast<float>(i) + 0.5f), leftCenter.y });
	}
}

void DigitText::SetColor(const Vector4& color) {
	for (const auto& sprite : chars_) {
		sprite->SetColor(color);
	}
}

void DigitText::Draw() {
	for (int i = 0; i < charCount_; i++) {
		chars_[i]->Draw();
	}
}

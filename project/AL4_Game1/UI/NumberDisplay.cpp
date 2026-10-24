#include "NumberDisplay.h"
#include <algorithm>
#include <string>

void NumberDisplay::Initialize(uint32_t textureHandle, int maxDigits) {
	sprites_.clear();
	maxValue_ = 0;

	for (int i = 0; i < maxDigits; ++i) {
		// アンカー(0.5, 0.5) = 画像の中心を基準にする(拡大しても、中心から広がる)
		// Sprite::Create は new した物を返すので、unique_ptr に預けて、自動で解放させる
		sprites_.push_back(std::unique_ptr<Sprite>(
			Sprite::Create(textureHandle, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f })));

		// 最大値を作る: 1桁なら9、2桁なら99、3桁なら999...
		maxValue_ = maxValue_ * 10 + 9;
	}
}

void NumberDisplay::SetValue(int value) {
	value_ = std::clamp(value, 0, maxValue_);
}

void NumberDisplay::SetColor(const Vector4& color) {
	for (auto& sprite : sprites_) {
		sprite->SetColor(color);
	}
}

void NumberDisplay::Draw() {
	// 数を文字にして、1文字ずつ見る(123 → "1" "2" "3")
	const std::string text = std::to_string(value_);

	// 1桁の大きさ(画面上)。高さを基準にして、幅は画像の縦横比に合わせる
	const float height = digitSize_ * scale_;
	const float width = height * (kCellWidth / kCellHeight);
	const float totalWidth = width * static_cast<float>(text.size());

	// 一番左の桁の、左端のX座標(Align で決まる)
	float left = position_.x;
	if (align_ == Align::kCenter) {
		left -= totalWidth * 0.5f;
	}
	else if (align_ == Align::kRight) {
		left -= totalWidth;
	}

	for (size_t i = 0; i < text.size() && i < sprites_.size(); ++i) {
		const int digit = text[i] - '0';   // 文字 '7' → 数 7

		Sprite* sprite = sprites_[i].get();
		// 画像の中から、この数字のマスだけを切り出す(digit番目のマス)
		sprite->SetTextureLeftTop({ static_cast<float>(digit) * kCellWidth, 0.0f });
		sprite->SetTextureSize({ kCellWidth, kCellHeight });
		// 画面に出す大きさと、場所(アンカーが中心なので、桁の中心を指定する)
		sprite->SetSize({ width, height });
		sprite->SetPosition({ left + width * (static_cast<float>(i) + 0.5f), position_.y });
		sprite->Draw();
	}
}

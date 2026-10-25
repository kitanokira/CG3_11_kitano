#include "NumberDisplay.h"
#include <algorithm>
#include <cmath>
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

float NumberDisplay::GetTotalWidth() const {
	// 1桁の幅 × 桁数(いま表示する数の桁数。123 なら 3桁)
	const float width = digitSize_ * scale_ * (kCellWidth / kCellHeight);
	return width * static_cast<float>(std::to_string(value_).size());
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

	// 回転の軸 = 数字全体の中心(ここを中心に、桁の並びごと回す)
	const float centerX = left + totalWidth * 0.5f;
	const float centerY = position_.y;
	const float cosR = std::cos(rotation_);
	const float sinR = std::sin(rotation_);

	for (size_t i = 0; i < text.size() && i < sprites_.size(); ++i) {
		const int digit = text[i] - '0';   // 文字 '7' → 数 7

		// この桁の中心が、全体の中心から、横にどれだけ離れているか(回転する前の値)
		const float offsetX = width * (static_cast<float>(i) + 0.5f) - totalWidth * 0.5f;

		Sprite* sprite = sprites_[i].get();
		// 画像の中から、この数字のマスだけを切り出す(digit番目のマス)
		sprite->SetTextureLeftTop({ static_cast<float>(digit) * kCellWidth, 0.0f });
		sprite->SetTextureSize({ kCellWidth, kCellHeight });
		// 画面に出す大きさ
		sprite->SetSize({ width, height });
		// 場所: 横のずれ(offsetX, 0)を回転させてから、全体の中心に足す(アンカーが中心なので、桁の中心を指定する)
		// 回転の式は、Engine の MakeRotateZMatrix と同じ向き(x' = x*cos - y*sin, y' = x*sin + y*cos)。y のずれは 0 なので、式が短くなる
		sprite->SetPosition({ centerX + offsetX * cosR, centerY + offsetX * sinR });
		// 桁の画像そのものも、同じ角度だけ傾ける(位置だけ回すと、数字が立ったまま並びだけ傾く)
		sprite->SetRotation(rotation_);
		sprite->Draw();
	}
}

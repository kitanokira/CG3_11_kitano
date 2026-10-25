#include "UIImage.h"

void UIImage::Initialize(uint32_t textureHandle, const Vector2& size) {
	baseSize_ = size;
	// アンカー(0.5, 0.5) = 中心を基準にする(拡大しても、中心から広がる)
	// Sprite::Create は new した物を返すので、unique_ptr に預けて、自動で解放させる
	sprite_.reset(Sprite::Create(textureHandle, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f }));
}

void UIImage::SetColor(const Vector4& color) {
	sprite_->SetColor(color);
}

void UIImage::Draw() {
	sprite_->SetSize({ baseSize_.x * scale_, baseSize_.y * scale_ });
	sprite_->SetPosition(position_);
	sprite_->Draw();
}

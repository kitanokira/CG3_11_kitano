#include "GaugeBar.h"
#include <algorithm>

void GaugeBar::Initialize(uint32_t frameTexture, uint32_t fillTexture, const Vector2& position,
	const Vector2& frameSize, const Vector2& fillOffset, const Vector2& fillSize) {
	// 左上を基準にする(アンカーの初期値のまま)
	frame_.reset(Sprite::Create(frameTexture, position));
	frame_->SetSize(frameSize);

	fill_.reset(Sprite::Create(fillTexture, { position.x + fillOffset.x, position.y + fillOffset.y }));
	fillSize_ = fillSize;
}

void GaugeBar::SetRatio(float ratio) {
	ratio_ = std::clamp(ratio, 0.0f, 1.0f);
}

void GaugeBar::SetFillColor(const Vector4& color) {
	fill_->SetColor(color);
}

void GaugeBar::Draw() {
	// 枠は、いつも出す
	frame_->Draw();

	// 中身は、空のときは出さない(幅 0 の絵を、出さないため)
	if (ratio_ <= 0.0f) {
		return;
	}

	// 画像を、左から ratio の割合だけ切り取り、同じ割合の幅で出す(つぶさずに、右端だけ短くなる)
	fill_->SetTextureLeftTop({ 0.0f, 0.0f });
	fill_->SetTextureSize({ kFillTexWidth * ratio_, kFillTexHeight });
	fill_->SetSize({ fillSize_.x * ratio_, fillSize_.y });
	fill_->Draw();
}

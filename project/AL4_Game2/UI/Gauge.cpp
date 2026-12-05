#include "Gauge.h"
#include "../GameConfig.h"
#include <algorithm>

void Gauge::Initialize(uint32_t frameTexture, uint32_t fillTexture, const Vector2& position, const Vector4& color) {
	// 枠
	// - 指定した位置(左上)に置く
	// - 表示サイズ = 画像の元のサイズ × kScale(例: 720 × 72 → 360 × 36)
	frame_ = Sprite::Create(frameTexture, position);
	const Vector2 frameTextureSize = frame_->GetTextureOriginalSize();
	frame_->SetSize({ frameTextureSize.x * UiConfig::kScale, frameTextureSize.y * UiConfig::kScale });

	// 中身
	// - 満タンのときのサイズを覚えておく(SetRatio で、ここから縮める)
	// - 表示サイズ = 画像の元のサイズ × kScale(例: 708 × 60 → 354 × 30)
	// - 位置は、下で枠の内側に置き直すので、ここでは仮に枠と同じ位置
	fill_ = Sprite::Create(fillTexture, position, color);
	fillTextureSize_ = fill_->GetTextureOriginalSize();
	fillScreenSize_ = { fillTextureSize_.x * UiConfig::kScale, fillTextureSize_.y * UiConfig::kScale };
	fill_->SetSize(fillScreenSize_);

	// 中身を、枠の内側にぴったり置く
	// - 枠の太さ = (枠の画像のサイズ - 中身の画像のサイズ) ÷ 2
	//   - サイズの差は「左の枠 + 右の枠」の2本分なので、2で割ると、片側1本の太さになる
	//   - 例: (720 - 708) ÷ 2 = 6
	// - この太さは2倍サイズの画像で数えた値なので、kScale を掛けて、画面のピクセルに直す
	//   - 例: 6 × 0.5 = 3
	// - 中身の位置 = 枠の位置 + 画面での枠の太さ
	//   - 例: 枠が (24, 628) なら、中身は (27, 631)
	// - 画像を作り直して枠の太さが変わっても、ここは自動で合う
	const float borderX = (frameTextureSize.x - fillTextureSize_.x) * 0.5f;
	const float borderY = (frameTextureSize.y - fillTextureSize_.y) * 0.5f;
	fill_->SetPosition({ position.x + borderX * UiConfig::kScale, position.y + borderY * UiConfig::kScale });
}

void Gauge::SetRatio(float ratio) {
	ratio = std::clamp(ratio, 0.0f, 1.0f);

	// 表示の幅と、画像を切り出す幅を、同じ割合で縮める
	// - 表示の幅だけ縮める → 中身の絵全体が、横にぎゅっと潰れる
	// - 両方縮める → 絵の左側だけを、元の大きさのまま出す = 右から欠けていく
	// - 切り出しの左上は (0, 0) のまま(画像の左端から、割合の分だけ切り出す)
	// - 左上が固定なのは、アンカーが (0, 0) だから(アンカーが真ん中だと、左右の両方から縮む)
	fill_->SetSize({ fillScreenSize_.x * ratio, fillScreenSize_.y });
	fill_->SetTextureSize({ fillTextureSize_.x * ratio, fillTextureSize_.y });
}

void Gauge::SetColor(const Vector4& color) {
	fill_->SetColor(color);
}

void Gauge::Draw() {
	// 先に注文したものが、下になる
	// - 枠(中の暗い部分) → 中身 の順
	frame_->Draw();
	fill_->Draw();
}

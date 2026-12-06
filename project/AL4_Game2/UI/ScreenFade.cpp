#include "ScreenFade.h"
#include "Graphics/TextureManager.h"
#include <algorithm>

void ScreenFade::Initialize(const Vector3& color) {
	color_ = color;

	// 画面いっぱいの板
	// - 白に color を掛けた色になる(例: 白 × 黒 = 黒)
	// - 左上 (0, 0) に置いて、画面の大きさまで引き伸ばす(例: 1 × 1 → 1280 × 720)
	const uint32_t whiteTexture = TextureManager::GetInstance()->GetWhiteTextureHandle();
	sprite_ = Sprite::Create(whiteTexture, { 0.0f, 0.0f });
	const DirectXCommon* dxCommon = DirectXCommon::GetInstance();
	sprite_->SetSize({ static_cast<float>(dxCommon->GetWidth()), static_cast<float>(dxCommon->GetHeight()) });

	// 最初は透明
	alpha_ = 0.0f;
	ApplyAlpha();
}

void ScreenFade::StartFadeOut(float duration) {
	state_ = State::FadeOut;
	duration_ = duration;
	elapsed_ = 0.0f;
	alpha_ = 0.0f;   // 透明から始める
	ApplyAlpha();
}

void ScreenFade::StartFadeIn(float duration) {
	state_ = State::FadeIn;
	duration_ = duration;
	elapsed_ = 0.0f;
	alpha_ = 1.0f;   // 覆われた状態から始める(最初のフレームから、もう黒い)
	ApplyAlpha();
}

void ScreenFade::Update(float deltaTime) {
	if (state_ == State::None) {
		return;
	}

	// 進み具合 = 経った時間 ÷ かける時間(0 = 始まったところ、1 = 終わり)
	// - 例: 0.6 秒のフェードで 0.3 秒経った → 0.3 ÷ 0.6 = 0.5(半分)
	// - 1 を超えないように、1 で止める(終わったあとも、最後の状態のまま)
	// - duration が 0 のときは、割り算をせずに、すぐ終わりにする(0 で割らないように)
	elapsed_ = (std::min)(elapsed_ + deltaTime, duration_);
	const float progress = (duration_ > 0.0f) ? elapsed_ / duration_ : 1.0f;

	// 進み具合を、不透明さにする
	// - フェードアウト: そのまま(例: 0.5 → α 0.5。だんだん黒く)
	// - フェードイン: 1 から引く(例: 0.5 → α 0.5、0.8 → α 0.2。だんだん明るく)
	alpha_ = (state_ == State::FadeOut) ? progress : 1.0f - progress;
	ApplyAlpha();
}

void ScreenFade::Draw() {
	// 透明なときは、描く注文を出さない(見えない板を描くのは無駄なので)
	if (alpha_ <= 0.0f) {
		return;
	}
	sprite_->Draw();
}

void ScreenFade::ApplyAlpha() {
	sprite_->SetColor({ color_.x, color_.y, color_.z, alpha_ });
}
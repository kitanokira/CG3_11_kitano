#include "ChainPopup.h"
#include "../GameConfig.h"
#include "../Util/GameAssets.h"
#include "../Util/GameUtil.h"
#include <algorithm>
#include <iterator>
#include <string>

namespace {
	// 連鎖数の文字は、いちばん多くて2桁(99連鎖まで)
	constexpr int kMaxDigits = 2;

	// 連鎖数から、色を選ぶ
	// - 表の0番目が kChainMinCount(2連鎖)の色。表より多い連鎖は、最後の色を使う
	// - 例: 3連鎖 → 3 - 2 = 1 番目(黄)、9連鎖 → 表の最後(赤)
	Vector4 GetChainColor(int chainCount) {
		const int tableSize = static_cast<int>(std::size(UiConfig::kChainColors));
		const int index = std::clamp(chainCount - UiConfig::kChainMinCount, 0, tableSize - 1);
		return UiConfig::kChainColors[index];
	}
}

void ChainPopup::Initialize() {
	digits_.Initialize(GameAssets::GetTexture(TextureId::CounterDigits), kMaxDigits);

	// 「連鎖!」は、左端の真ん中 (0, 0.5) を基準に置く(数字のすぐ右から始まるように)
	label_ = Sprite::Create(GameAssets::GetTexture(TextureId::ChainLabel), UiConfig::kChainCenter,
		{ 1.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, 0.5f });
	// ふだんの大きさ = 画像の元の大きさ × 表示倍率(例: 166 × 80 → 83 × 40。数字と同じ高さ)
	const Vector2 originalSize = label_->GetTextureOriginalSize();
	labelSize_ = { originalSize.x * UiConfig::kScale, originalSize.y * UiConfig::kScale };

	isVisible_ = false;
}

void ChainPopup::Show(int chainCount) {
	if (chainCount < UiConfig::kChainMinCount) {
		return;
	}

	// 文字(例: 3 → "3")。2桁より多い分は、DigitText が切り捨てる
	digits_.SetText(std::to_string(chainCount));

	// 連鎖が多いほど大きくする
	// - 倍率 = 1 + (連鎖数 - 最小の連鎖数) × 1連鎖ごとの割合
	// - 例: 2連鎖 → 1.0 倍、4連鎖 → 1 + 2 × 0.15 = 1.3 倍。kChainMaxScaleCount より多い連鎖は、そこで止める
	const int countForSize = (std::min)(chainCount, UiConfig::kChainMaxScaleCount);
	sizeRate_ = 1.0f + static_cast<float>(countForSize - UiConfig::kChainMinCount) * UiConfig::kChainScalePerCount;

	color_ = GetChainColor(chainCount);

	// 最初から弾ませ直す
	timer_ = 0.0f;
	isVisible_ = true;
}

void ChainPopup::Update(float deltaTime) {
	if (!isVisible_) {
		return;
	}

	timer_ += deltaTime;
	if (timer_ >= UiConfig::kChainShowTime) {
		isVisible_ = false;   // 消えきった
		return;
	}

	// 弾む大きさ
	// - 進み具合 = 経過秒 ÷ 弾む秒(0 → 1。弾み終わったら 1 で止める)
	// - 例: 弾む秒 0.25、経過 0.1 → 0.4
	const float popProgress = (std::min)(timer_ / UiConfig::kChainPopTime, 1.0f);
	Layout(GameUtil::EaseOutBack(popProgress) * sizeRate_);

	// 濃さ(最後の kChainFadeTime 秒で、1 → 0 にする)
	// - 濃さ = 残りの秒 ÷ 消える秒(1 より大きいときは 1)
	// - 例: 出ている秒 1.2、消える秒 0.3、経過 1.05 → 残り 0.15 ÷ 0.3 = 0.5
	const float remainTime = UiConfig::kChainShowTime - timer_;
	const float alpha = (std::min)(remainTime / UiConfig::kChainFadeTime, 1.0f);
	const Vector4 color = { color_.x, color_.y, color_.z, color_.w * alpha };
	digits_.SetColor(color);
	label_->SetColor(color);
}

void ChainPopup::Draw() {
	if (!isVisible_) {
		return;
	}
	digits_.Draw();
	label_->Draw();
}

void ChainPopup::Layout(float scale) {
	// 全体の幅 = 数字の幅 + 「連鎖!」の幅(どちらも、今の倍率を掛けた大きさ)
	// - 左端 = 真ん中 - 全体の幅の半分(真ん中から大きくなるので、弾んでも位置がずれない)
	// - 例: 倍率 1 で「3」(24) + 「連鎖!」(83) = 107 → 左端 = 640 - 53.5 = 586.5
	const float digitsWidth = digits_.GetWidth(scale);
	const Vector2 labelSize = { labelSize_.x * scale, labelSize_.y * scale };
	const float totalWidth = digitsWidth + labelSize.x;
	const float left = UiConfig::kChainCenter.x - totalWidth / 2.0f;

	digits_.Layout({ left, UiConfig::kChainCenter.y }, scale);

	label_->SetSize(labelSize);
	label_->SetPosition({ left + digitsWidth, UiConfig::kChainCenter.y });
}

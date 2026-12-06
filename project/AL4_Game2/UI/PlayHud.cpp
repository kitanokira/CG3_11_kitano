#include "PlayHud.h"
#include "../GameConfig.h"
#include "../Util/GameAssets.h"
#include "../Player/Player.h"
#include "../Player/PlayerConfig.h"
#include "../Enemy/Boss.h"
#include "../Enemy/BossConfig.h"
#include<algorithm>
#include<string>


namespace {
	// UI の画像を1枚作る(表示サイズ = 元のサイズ × kScale)
	// - position: anchor で決めた点の位置(例: アンカー (0.5, 0.5) なら画像の真ん中、(1, 0.5) なら右端の真ん中)
	std::unique_ptr<Sprite> CreateUiSprite(TextureId id, const Vector2& position, const Vector2& anchor) {
		auto sprite = Sprite::Create(GameAssets::GetTexture(id), position, { 1.0f, 1.0f, 1.0f, 1.0f }, anchor);
		const Vector2 size = sprite->GetTextureOriginalSize();
		sprite->SetSize({ size.x * UiConfig::kScale, size.y * UiConfig::kScale });
		return sprite;
	}
}

void PlayHud::Initialize() {
	// 画像は、起動時に GameAssets が読み込み済み。呼び名で取り出すだけ
	bossHp_.Initialize(GameAssets::GetTexture(TextureId::BossHpFrame), GameAssets::GetTexture(TextureId::BossHpFill),
		UiConfig::kBossHpPosition, UiConfig::kBossHpColor);
	playerHp_.Initialize(GameAssets::GetTexture(TextureId::PlayerHpFrame), GameAssets::GetTexture(TextureId::PlayerHpFill),
		UiConfig::kPlayerHpPosition, UiConfig::kPlayerHpColor);
	needle_.Initialize(GameAssets::GetTexture(TextureId::NeedleFrame), GameAssets::GetTexture(TextureId::NeedleFill),
		UiConfig::kNeedlePosition, UiConfig::kNeedleColor);

	// 「HP」の文字
	// - 表示サイズ = 画像の元のサイズ × kScale(ゲージと同じ考え方)
	hpLabel_ = Sprite::Create(GameAssets::GetTexture(TextureId::PlayerHpLabel), UiConfig::kHpLabelPosition);
	const Vector2 labelTextureSize = hpLabel_->GetTextureOriginalSize();
	hpLabel_->SetSize({ labelTextureSize.x * UiConfig::kScale, labelTextureSize.y * UiConfig::kScale });

	// 操作説明(右下): 1行 = マウス・パッド・文字
	// - アイコンは真ん中 (0.5, 0.5)、文字は右端の真ん中 (1, 0.5) を基準に置く(文字の長さが違っても、右端がそろう)
	const Vector2 center = { 0.5f, 0.5f };
	const Vector2 rightCenter = { 1.0f, 0.5f };
	controlGuide_.push_back(CreateUiSprite(TextureId::IconMouseLeft, { UiConfig::kGuideMouseIconX, UiConfig::kGuideBubbleY }, center));
	controlGuide_.push_back(CreateUiSprite(TextureId::IconPadZr, { UiConfig::kGuidePadIconX,   UiConfig::kGuideBubbleY }, center));
	controlGuide_.push_back(CreateUiSprite(TextureId::TextBubbleShot, { UiConfig::kGuideTextRightX, UiConfig::kGuideBubbleY }, rightCenter));
	controlGuide_.push_back(CreateUiSprite(TextureId::IconMouseRight, { UiConfig::kGuideMouseIconX, UiConfig::kGuideNeedleY }, center));
	controlGuide_.push_back(CreateUiSprite(TextureId::IconPadA, { UiConfig::kGuidePadIconX,   UiConfig::kGuideNeedleY }, center));
	controlGuide_.push_back(CreateUiSprite(TextureId::TextNeedleShot, { UiConfig::kGuideTextRightX, UiConfig::kGuideNeedleY }, rightCenter));

	//目標の撃破数
	//目標数：」は左端の真ん中 (0, 0.5) を基準に置く(位置は LayoutKillCounter で決める)
	counterLabel_ = CreateUiSprite(TextureId::CounterLabel,UiConfig::kCounterCenter,{0.0f,0.5f});
	// 数字は5枚作っておき、それぞれ、数字の画像から1マスだけ切り出して使う
	// 切り出す大きさ = 1マス(56 × 80)、表示サイズ = その kScale 倍(28 × 40)
	const uint32_t digitsTexture = GameAssets::GetTexture(TextureId::CounterDigits);
	constexpr int kMaxChars = 5;   // 「10/10」
	for (int i = 0; i < kMaxChars; i++) {
		auto digit = Sprite::Create(digitsTexture,UiConfig::kCounterCenter,{1.0f,1.0f,1.0f,1.0f},{0.5f,0.5f});
		const float cellHeight = digit->GetTextureOriginalSize().y;
		digit->SetTextureSize({ UiConfig::kCounterDigitCellWidth, cellHeight });
		digit->SetSize({ UiConfig::kCounterDigitCellWidth * UiConfig::kScale, cellHeight * UiConfig::kScale });
		counterChars_.push_back(std::move(digit));
	}


}

void PlayHud::Update(const Player& player, const Boss& boss,int killCount) {
	// プレイヤーの HP
	// - 割合 = 今の HP ÷ 最大 HP(例: 6 ÷ 10 = 0.6)
	// - どちらも int なので、float にしてから割る(int のまま割ると、小数が切り捨てられて 0 か 1 になる)
	playerHp_.SetRatio(static_cast<float>(player.GetHp()) / static_cast<float>(PlayerConfig::kMaxHp));

	// 針のインターバル
	// - 残りクールタイム ÷ クールタイム = まだ待つ割合(撃った直後 = 1、撃てる = 0)
	// - 1 からそれを引いて「たまった割合」にする(撃った直後 = 空、撃てる = 満タン)
	needle_.SetRatio(1.0f - player.GetNeedleCooldown() / PlayerConfig::kNeedleCooldown);

	// ボスの HP
	// - 出現していて、まだ倒されていない間だけ出す
	// - 割合 = 今の HP ÷ 最大 HP
	isBossVisible_ = boss.IsActive();
	if (isBossVisible_) {
		bossHp_.SetRatio(boss.GetHp() / BossConfig::kMaxHp);
	}

	//目標の撃破数(ボスが出る前だけ。数が変わった時だけ並べなおす)
	isCounterVisible_ = !boss.IsActive() && !boss.IsDefeated();
	if (isCounterVisible_&& killCount != shownKillCount_) {
		shownKillCount_ = killCount;
		LayoutKillCounter(killCount);
	}
}

void PlayHud::LayoutKillCounter(int killCount) {
	//出す文字
	//目標より多くは出さない
	// - (std::min) とかっこで囲むのは、Windows.h の min マクロに置き換えられないようにするため
	const int target = BossConfig::kAppearKillCount;
	const std::string text = std::to_string((std::min)(killCount,target))+"/"+
		std::to_string(target);
	//一文字一文字をカウントして数を数える
	counterCharCount_ = (std::min)(static_cast<int>(text.size()), static_cast<int>(
		counterChars_.size()));

	// 全体の幅 = 「目標数：」の幅 + 文字数 × 1文字の幅(例: 112 + 4 × 24 = 208)
	// - 左端 = 真ん中 - 全体の幅の半分(例: 640 - 104 = 536)
	const float labelWidth = counterLabel_->GetTextureOriginalSize().x * UiConfig::kScale;
	const float totalWidth = labelWidth + UiConfig::kCounterCharAdvance * static_cast<float>(counterCharCount_);

	const float left = UiConfig::kCounterCenter.x - totalWidth / 2.0f;
	counterLabel_->SetPosition({ left, UiConfig::kCounterCenter.y });

	for (int i = 0; i < counterCharCount_; i++) {
		// 画像の何マス目か('0'〜'9' → 0〜9、'/' → 10)
		// - '3' - '0' = 3(文字コードは '0' から順に並んでいるので、引き算で数字になる)
		const char c = text[i];
		const int cell = (c == '/') ? 10 : (c - '0');
		Sprite* sprite = counterChars_[i].get();
		sprite->SetTextureLeftTop({ UiConfig::kCounterDigitCellWidth * static_cast<float>(cell), 0.0f });
		// 位置: 「目標数：」の右から、1文字ずつ進める(アンカーが真ん中なので、半文字ずらす)
		sprite->SetPosition({ left + labelWidth + UiConfig::kCounterCharAdvance * (static_cast<float>(i) + 0.5f), UiConfig::kCounterCenter.y });
	}

}

void PlayHud::Draw() {
	// 先に注文したものが、下になる
	// - 「HP」の文字は、HP のゲージより後に注文する(満タンでも、文字が隠れないように)
	if (isBossVisible_) {
		bossHp_.Draw();
	}
	playerHp_.Draw();
	hpLabel_->Draw();
	needle_.Draw();

	// 目標の撃破数
	if (isCounterVisible_) {
		counterLabel_->Draw();
		for (int i = 0; i < counterCharCount_; i++) {
			counterChars_[i]->Draw();
		}
	}

	// 操作説明(ずっと出す)
	for (auto& sprite : controlGuide_) {
		sprite->Draw();
	}
}

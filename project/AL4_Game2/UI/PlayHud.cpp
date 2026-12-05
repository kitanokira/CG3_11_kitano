#include "PlayHud.h"
#include "../GameConfig.h"
#include "../Util/GameAssets.h"
#include "../Player/Player.h"
#include "../Player/PlayerConfig.h"
#include "../Enemy/Boss.h"
#include "../Enemy/BossConfig.h"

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
}

void PlayHud::Update(const Player& player, const Boss& boss) {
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
}

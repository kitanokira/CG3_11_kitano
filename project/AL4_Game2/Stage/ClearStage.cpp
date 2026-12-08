#include "ClearStage.h"
#include "StageConfig.h"
#include "../Enemy/BossConfig.h"
#include "../Util/GameAssets.h"
#include <cmath>
#include <numbers>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void ClearStage::Initialize(Camera* camera) {
	using namespace ClearStageConfig;

	// 海・空・太陽・船(置き方だけ、クリア用の値を渡す)
	sea_.Initialize(camera, kSettings);

	// 泡
	bubbles_.Initialize(GameAssets::GetTexture(TextureId::TitleBubble));

	// ロゴ(フェードで明るくなるのを待ってから、弾んで出る)
	logo_.Initialize(GameAssets::GetTexture(TextureId::ClearLogo), kLogoPosition, kLogoDelay, kLogoPopTime);

	// ── 倒したサメ ──
	// - 腹を上にする = Z の回転を π(180度)。前後の軸のまわりに、くるっと裏返す
	// - 高さは Update で、水面(y = 0)を真ん中に上下させるので、体の下半分は水に沈んで見える
	defeatedBoss_.SetModel(GameAssets::GetModel(ModelId::Fish));
	defeatedBoss_.transform.translation_ = kDefeatedBossPosition;
	defeatedBoss_.transform.rotation_ = { 0.0f, kDefeatedBossYaw, std::numbers::pi_v<float> };
	defeatedBoss_.transform.scale_ = { BossConfig::kScale, BossConfig::kScale, BossConfig::kScale };
	Material& bossMaterial = defeatedBoss_.CreateOwnMaterial();
	bossMaterial.SetColor(BossConfig::kBodyColor);
}

void ClearStage::Update(float deltaTime) {
	time_ += deltaTime;

	sea_.Update(deltaTime);
	bubbles_.Update(deltaTime);
	logo_.Update(deltaTime);

	// 倒したサメを、波に合わせて上下させる
	// - 幅と速さは船と同じ(SeaStageConfig)
	// - 時間を kDefeatedBossBobDelay 秒ずらす(船と同時に上下すると、くっついて動いて見える)
	// - 例: 幅 0.1 → y は -0.1 ～ +0.1 を行き来する
	defeatedBoss_.transform.translation_.y =
		std::sin((time_ + ClearStageConfig::kDefeatedBossBobDelay) * SeaStageConfig::kBobSpeed) * SeaStageConfig::kBobHeight;
}

void ClearStage::Draw() {
	// 背景(3D)はエンジンが描くので、ここは画像だけ
	// 先に注文したものが下になる → 泡はロゴの後ろに出したいので、先
	bubbles_.Draw();
	logo_.Draw();
}

#ifdef USE_IMGUI
void ClearStage::DrawImGui() {
	sea_.DrawImGui();
	if (ImGui::TreeNode("Defeated Boss")) {
		ImGui::DragFloat3("Position", &defeatedBoss_.transform.translation_.x, 0.1f);
		ImGui::DragFloat3("Rotation", &defeatedBoss_.transform.rotation_.x, 0.01f);
		ImGui::TreePop();
	}
}
#endif

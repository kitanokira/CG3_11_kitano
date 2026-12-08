#include "GameOverStage.h"
#include "StageConfig.h"
#include "../Enemy/BossConfig.h"
#include "../Util/GameAssets.h"
#include <cmath>
#include <numbers>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void GameOverStage::Initialize(Camera* camera) {
	using namespace GameOverStageConfig;

	// 海・夕焼けの空・沈みかけの太陽・止まった船(置き方だけ、ゲームオーバー用の値を渡す)
	sea_.Initialize(camera, kSettings);

	// ロゴ(フェードで明るくなり、サメが見えてから、弾んで出る)
	logo_.Initialize(GameAssets::GetTexture(TextureId::GameOverLogo), kLogoPosition, kLogoDelay, kLogoPopTime);

	// ── 船のまわりを回るサメ ──
	shark_.SetModel(GameAssets::GetModel(ModelId::Fish));
	shark_.transform.scale_ = { BossConfig::kScale, BossConfig::kScale, BossConfig::kScale };
	Material& sharkMaterial = shark_.CreateOwnMaterial();
	sharkMaterial.SetColor(BossConfig::kBodyColor);

	// 最初の位置(Update を待たずに置く。置かないと、最初の1フレームだけ原点に出る)
	sharkAngle_ = kSharkStartAngle;
	PlaceShark();
}

void GameOverStage::Update(float deltaTime) {
	time_ += deltaTime;

	sea_.Update(deltaTime);
	logo_.Update(deltaTime);

	// サメを、円の上で進める
	// - 角度 += 速さ × 経過秒(例: 速さ 0.5、1フレーム 0.016秒 → 0.008 ラジアン進む)
	sharkAngle_ += GameOverStageConfig::kSharkCircleSpeed * deltaTime;
	PlaceShark();
}

void GameOverStage::PlaceShark() {
	using namespace GameOverStageConfig;
	const Vector3& center = kSettings.boatPosition;

	// 円の上の位置
	// - 中心 + (sin(角度), 0, cos(角度)) × 半径
	// - 例: 角度 0 → 船の奥、角度 π/2(1.57)→ 船の右、角度 π(3.14)→ 船の手前
	shark_.transform.translation_.x = center.x + std::sin(sharkAngle_) * kSharkCircleRadius;
	shark_.transform.translation_.z = center.z + std::cos(sharkAngle_) * kSharkCircleRadius;

	// 高さ: 少し沈めたところを真ん中に、波に合わせて上下する(幅と速さは船と同じ)
	shark_.transform.translation_.y = kSharkDepth + std::sin(time_ * SeaStageConfig::kBobSpeed) * SeaStageConfig::kBobHeight;

	// 向き: 円の進む向き(接線)を向く
	// - 角度が増えるときの進む向き = (cos(角度), 0, -sin(角度))
	// - 向き(Y の回転)にすると、角度 + π/2(例: 角度 0 → 1.57 = 右を向く。奥にいるときは、右へ進む)
	shark_.transform.rotation_.y = sharkAngle_ + std::numbers::pi_v<float> / 2.0f;
}

void GameOverStage::Draw() {
	// 背景(3D)はエンジンが描くので、ここは画像だけ
	logo_.Draw();
}

#ifdef USE_IMGUI
void GameOverStage::DrawImGui() {
	sea_.DrawImGui();
	if (ImGui::TreeNode("Shark")) {
		ImGui::DragFloat("Angle", &sharkAngle_, 0.01f);
		ImGui::TreePop();
	}
}
#endif

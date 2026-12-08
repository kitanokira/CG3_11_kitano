#include "TitleScene.h"
#include "../GameConfig.h"
#include "../Stage/StageConfig.h"
#include "../Util/GameAssets.h"
#include "../Util/GameSound.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void TitleScene::Initialize() {
	// カメラ
	// - ここでは、作って登録するだけ
	// - 置く場所と行列の更新は、stage_.Initialize が行う
	camera_.Initialize();
	CameraManager::GetInstance()->Register("main", &camera_);

	GameSound::PlayBGM(SoundId::BgmTitle);

	// 背景(海・空・太陽・船)
	// - 3D はエンジンが先に描くので、下の画像(泡・ロゴ・ボタン)は、いつもその手前に出る
	stage_.Initialize(&camera_, TitleStageConfig::kSettings);

	// 泡
	bubbles_.Initialize(GameAssets::GetTexture(TextureId::TitleBubble));

	// ロゴとボタン
	// - アンカー (0.5, 0.5) = 位置が画像の真ん中(例: x = 640 なら、画面の左右の真ん中)
	// - 画面での大きさ = 画像の元の大きさ × kScale(例: ロゴ 1600 × 720 → 800 × 360)
	logo_ = Sprite::Create(GameAssets::GetTexture(TextureId::TitleLogo), UiConfig::kTitleLogoPosition, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });
	const Vector2 logoSize = logo_->GetTextureOriginalSize();
	logo_->SetSize({ logoSize.x * UiConfig::kScale, logoSize.y * UiConfig::kScale });

	startButton_ = Sprite::Create(GameAssets::GetTexture(TextureId::ButtonStart), UiConfig::kButtonPosition, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });
	const Vector2 buttonSize = startButton_->GetTextureOriginalSize();
	startButton_->SetSize({ buttonSize.x * UiConfig::kScale, buttonSize.y * UiConfig::kScale });
}

void TitleScene::Update() {
	const float deltaTime = TimeManager::GetDeltaTime();

	stage_.Update(deltaTime);
	bubbles_.Update(deltaTime);

	// SPACE か Aボタンで、ゲームへ
	if (Input::IsKeyTrigger(DIK_SPACE) || Input::IsPadButtonTrigger(XINPUT_GAMEPAD_A)) {
		GameSound::PlaySE(SoundId::SeDecision);   // シーンが切り替わっても、音は鳴り続ける
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}

#ifdef USE_IMGUI
	ImGui::Begin("Title");
	ImGui::Text("BUBBLE BUSTER");
	ImGui::Text("SPACE / A : Start");
	stage_.DrawImGui();
	ImGui::End();
#endif
}

void TitleScene::Draw() {
	// 背景(海・空・太陽・船)は、エンジンが自動で描くので、ここには書かない
	// 先に注文したものが下になる → 泡はロゴとボタンの後ろに出したいので、いちばん先
	bubbles_.Draw();
	logo_->Draw();
	startButton_->Draw();
}

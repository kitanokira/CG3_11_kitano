#include "ResultScene.h"
#include"../GameConfig.h"
#include "../Stage/ClearStage.h"
#include "../Stage/GameOverStage.h"
#include "../Util/GameAssets.h"
#include "../Util/GameSound.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void ResultScene::Initialize() {
	// カメラ
	// - ここでは、作って登録するだけ
	// - 背景があるときは、置く場所と行列の更新は stage_ が行う
	camera_.Initialize();
	camera_.Update();
	CameraManager::GetInstance()->Register("main", &camera_);

	// GamePlayScene が置いていった結果を受け取る
	result_ = ResultData::lastResult;

	// 結果に合わせた BGM(前のシーンの曲は、PlayBGM が止める)
	GameSound::PlayBGM(result_ == GameResult::Clear ? SoundId::BgmClear : SoundId::BgmGameOver);

	// 結果に合わせた背景と演出を、1つだけ作る(結果で分けるのは、ここだけ)
	switch (result_) {
	case GameResult::Clear:
		stage_ = std::make_unique<ClearStage>();
		break;
	case GameResult::GameOver:
		stage_ = std::make_unique<GameOverStage>();
		break;
	}
	if (stage_) {
		stage_->Initialize(&camera_);
	}

	fade_.Initialize();
	fade_.StartFadeIn(EndingConfig::kResultFadeInTime);

	// ボタン(タイトルの START と同じ置き方)
	titleButton_ = Sprite::Create(GameAssets::GetTexture(TextureId::ButtonTitle), UiConfig::kButtonPosition, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });
	const Vector2 buttonSize = titleButton_->GetTextureOriginalSize();
	titleButton_->SetSize({ buttonSize.x * UiConfig::kScale, buttonSize.y * UiConfig::kScale });
}

void ResultScene::Update() {
	const float deltaTime = TimeManager::GetDeltaTime();

	fade_.Update(deltaTime);
	if (stage_) {
		stage_->Update(deltaTime);
	}

	// SPACE か Aボタンで、タイトルへ(明るくなって、演出が終わるまで、受け付けない)
	if (fade_.IsFinished() && IsStageReady() &&
		(Input::IsKeyTrigger(DIK_SPACE) || Input::IsPadButtonTrigger(XINPUT_GAMEPAD_A))) {
		GameSound::PlaySE(SoundId::SeDecision);
		SceneManager::GetInstance()->ChangeScene("TITLE");
	}

#ifdef USE_IMGUI
	ImGui::Begin("Result");
	// 結果によって、出す文字を分ける
	switch (result_) {
	case GameResult::Clear:
		ImGui::Text("GAME CLEAR!");
		break;
	case GameResult::GameOver:
		ImGui::Text("GAME OVER");
		break;
	}
	ImGui::Text("SPACE / A : Title");
	if (stage_) {
		stage_->DrawImGui();
	}
	ImGui::End();
#endif
}

void ResultScene::Draw() {
	// 背景(3D)は、エンジンが自動で描くので、ここには書かない
	// 先に注文したものが下になる → 演出の画像(泡など)は、ボタンの後ろに出したいので、いちばん先
	if (stage_) {
		stage_->Draw();
	}
	// ボタンは、演出が終わってから出す(フェードより先に注文する。フェードの板が上にかぶさる)
	if (IsStageReady()) {
		titleButton_->Draw();
	}
	fade_.Draw();
}

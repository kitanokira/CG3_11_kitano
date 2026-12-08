#include "ResultScene.h"
#include"../GameConfig.h"
#include "../Util/GameAssets.h"
#include "../Util/GameSound.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void ResultScene::Initialize() {
	camera_.Initialize();
	camera_.Update();
	CameraManager::GetInstance()->Register("main", &camera_);

	// GamePlayScene が置いていった結果を受け取る
	result_ = ResultData::lastResult;

	// 結果に合わせた BGM(前のシーンの曲は、PlayBGM が止める)
	GameSound::PlayBGM(result_ == GameResult::Clear ? SoundId::BgmClear : SoundId::BgmGameOver);

	fade_.Initialize();
	fade_.StartFadeIn(EndingConfig::kResultFadeInTime);

	// ボタン(タイトルの START と同じ置き方)
	titleButton_ = Sprite::Create(GameAssets::GetTexture(TextureId::ButtonTitle), UiConfig::kButtonPosition, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f });
	const Vector2 buttonSize = titleButton_->GetTextureOriginalSize();
	titleButton_->SetSize({ buttonSize.x * UiConfig::kScale, buttonSize.y * UiConfig::kScale });
}

void ResultScene::Update() {
	fade_.Update(TimeManager::GetDeltaTime());

	// SPACE か Aボタンで、タイトルへ 明るくなるまで受け付けない
	if (fade_.IsFinished() && 
		(Input::IsKeyTrigger(DIK_SPACE) || Input::IsPadButtonTrigger(XINPUT_GAMEPAD_A))) {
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
	ImGui::End();
#endif
}

void ResultScene::Draw() {
	titleButton_->Draw();   // フェードより先(フェードの板が上にかぶさる)
	fade_.Draw();
}

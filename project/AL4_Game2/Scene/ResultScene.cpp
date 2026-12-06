#include "ResultScene.h"
#include"../GameConfig.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void ResultScene::Initialize() {
	camera_.Initialize();
	camera_.Update();
	CameraManager::GetInstance()->Register("main", &camera_);

	// GamePlayScene が置いていった結果を受け取る
	result_ = ResultData::lastResult;

	fade_.Initialize();
	fade_.StartFadeIn(EndingConfig::kResultFadeInTime);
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
	fade_.Draw();
}

#include "TitleScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void TitleScene::Initialize() {
	camera_.Initialize();
	camera_.Update();
	CameraManager::GetInstance()->Register("main", &camera_);
}

void TitleScene::Update() {
	// SPACE か Aボタンで、ゲームへ
	if (Input::IsKeyTrigger(DIK_SPACE) || Input::IsPadButtonTrigger(XINPUT_GAMEPAD_A)) {
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}

#ifdef USE_IMGUI
	ImGui::Begin("Title");
	ImGui::Text("BUBBLE BUSTER");
	ImGui::Text("SPACE / A : Start");
	ImGui::End();
#endif
}

void TitleScene::Draw() {
	// 今は、描くものはない
}

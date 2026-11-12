#include "DemoScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void DemoScene::Initialize() {
	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	debugCamera_.Initialize();

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());
}

void DemoScene::Finalize() {
	// (Cameraは、デストラクタがCameraManagerへの登録を解除する)
}

void DemoScene::Update() {
#ifdef USE_IMGUI
	// デバッグカメラ(Spaceで切り替え)
	if (Input::IsKeyTrigger(DIK_SPACE)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
		CameraManager::GetInstance()->SetActiveCamera(isDebugCameraActive_ ? "debug" : "main");
	}
#endif

	if (isDebugCameraActive_) {
		debugCamera_.Update();   // デバッグカメラは、自分の定数バッファへ転送まで行う
	}
	else {
		camera_.Update();
	}

#ifdef USE_IMGUI
	DrawImGui();
#endif
}

void DemoScene::Draw() {
}

#ifdef USE_IMGUI
void DemoScene::DrawImGui() {
	ImGui::Begin("Demo (empty)");

	ImGui::Text("FPS (average): %.1f", ImGui::GetIO().Framerate);

	if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
		ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.01f, -100.0f, 100.0f);
	}

	ImGui::End();
}
#endif

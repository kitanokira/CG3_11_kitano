#include "GamePlayScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void GamePlayScene::Initialize() {
	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	debugCamera_.Initialize();

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	// (Cameraは、デストラクタがCameraManagerへの登録を解除するので、Finalizeでの後始末はいらない)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());
}

void GamePlayScene::Update() {
#ifdef USE_IMGUI
	// デバッグカメラの切り替え
	if (Input::IsKeyTrigger(DIK_SPACE)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
		// 描画に使うカメラを切り替える
		CameraManager::GetInstance()->SetActiveCamera(isDebugCameraActive_ ? "debug" : "main");
	}
#endif

	if (isDebugCameraActive_) {
		debugCamera_.Update(); // デバッグカメラは、自分の定数バッファへ転送まで行う
	}
	else {
		camera_.Update();
	}

	// ライト
	Engine::SetDirectionalLight(lightColor_, Normalize(lightDirection_), lightIntensity_);

#ifdef USE_IMGUI
	DrawImGui();
#endif
}

void GamePlayScene::Draw() {
	// まだ描く物はない
}

#ifdef USE_IMGUI
void GamePlayScene::DrawImGui() {
	ImGui::Begin("GamePlay");

	// カメラ
	if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
		ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.01f, -100.0f, 100.0f);
		ImGui::SliderAngle("CameraRotateX", &camera_.transform_.rotate.x);
		ImGui::SliderAngle("CameraRotateY", &camera_.transform_.rotate.y);
		ImGui::SliderAngle("CameraRotateZ", &camera_.transform_.rotate.z);
	}

	// ライト
	if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::ColorEdit4("LightColor", &lightColor_.x);
		ImGui::DragFloat3("LightDirection", &lightDirection_.x, 0.01f, -1.0f, 1.0f);
		ImGui::SliderFloat("Intensity", &lightIntensity_, 0.0f, 10.0f);
	}

	ImGui::End();
}
#endif

#include"ResultScene.h"
#include"../GameStats.h"

#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif


ResultScene::ResultScene() = default;

void  ResultScene::Initialize() {
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	CameraManager::GetInstance()->Register("main", &camera_);
	//----------------------------------------------------------
	// 手前(カメラ側)から、少し上と横の角度で照らす。向きは、光が進む方向
	Engine::SetDirectionalLight({ 1.0f, 1.0f, 1.0f, 1.0f }, Normalize({ 0.3f, -0.5f, 1.0f }), 1.0f);
}



void ResultScene::Update() {
	//カメラ更新処理
	camera_.Update();


	//シーンの切り替え
	if (Input::IsKeyTrigger(DIK_SPACE)) {
		nextScene_ = SceneID::kTitle;
		finished_ = true;
	}else if (Input::IsKeyTrigger(DIK_R)) {
		nextScene_ = SceneID::kGame;
		finished_ = true;
	}

#ifdef USE_IMGUI
	ImGui::Begin("Result");
	ImGui::Text("Score: %d", GameResult::lastStats.score);
	ImGui::Text("Max Combo: %d", GameResult::lastStats.maxCombo);
	ImGui::Text("Caught: %d", GameResult::lastStats.caughtCount);
	ImGui::Text("SPACE: Title   R: Retry");
	ImGui::End();
#endif
}



void  ResultScene::Draw() {
}


//=============================================
bool ResultScene::IsFinished() const {
	return finished_;
}

// ゲームシーンの次はタイトル画面(TitleScene)へ。GameSceneへ直接は行かない。
SceneID ResultScene::GetNextScene() const {
	return nextScene_;
}

ResultScene ::~ResultScene() = default;
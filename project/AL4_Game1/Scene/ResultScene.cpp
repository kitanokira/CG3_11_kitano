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
	ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)
	//----------------------------------------------------------
}



void ResultScene::Update() {
	//カメラ更新処理
	camera_.Update();

#ifdef USE_IMGUI
	ImGui::Begin("Result");
	ImGui::Text("Score: %d", GameResult::lastStats.score);
	ImGui::Text("Max Combo: %d", GameResult::lastStats.maxCombo);
	ImGui::Text("Caught: %d", GameResult::lastStats.caughtCount);
	ImGui::Text("SPACE: Retry   T: Title");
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
	return SceneID::kTitle;
}

ResultScene ::~ResultScene() = default;
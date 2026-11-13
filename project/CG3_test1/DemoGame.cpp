#include "DemoGame.h"
#include "SceneFactory.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void DemoGame::Start() {
	// このアプリ用のシーン工場を、SceneManagerに渡す(以降、シーンは名前で呼び出せる)
	SceneManager::GetInstance()->SetSceneFactory(std::make_unique<SceneFactory>());
	// 最初のシーンを決める(初期化は、最初のUpdateで、SceneManagerが行う)
	SceneManager::GetInstance()->ChangeScene("INSTANCING");
}

void DemoGame::Update() {
	// ESCキーで終了(ゲーム全体のことなので、ここに置く)
	if (Input::IsKeyTrigger(DIK_ESCAPE)) {
		RequestEnd();
	}

	// ImGuiの「Scenes」窓(ボタンでシーンを切り替える)。Game::Update()より前に呼ぶと、押したフレームで切り替わる
	SceneManager::GetInstance()->DrawImGui();

	// 操作説明(提出の条件: 操作は画面に常に表示しておく)
	DrawControlsImGui();

	Game::Update(); // 今のシーンのUpdate
}

void DemoGame::DrawControlsImGui() {
#ifdef USE_IMGUI
	// 画面の左下に、毎フレーム同じ位置で置く(動かせない・たためない)
	// 文字は英語にする(ImGuiに日本語フォントを読み込んでいないので、日本語は「?」になる)
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos({ 10.0f, displaySize.y - 10.0f }, ImGuiCond_Always, { 0.0f, 1.0f });
	ImGui::SetNextWindowBgAlpha(0.6f);
	ImGui::Begin("Controls", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse
		| ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
	ImGui::Text("ESC           : Quit");
	ImGui::Text("Scenes window : Switch scene");
	ImGui::Text("Space         : Main / Debug camera");
	ImGui::Text("Debug camera  : R-drag rotate / M-drag move / Wheel zoom");
	ImGui::Text("ImGui values  : Drag, or Ctrl+Click to type");
	ImGui::End();
#endif
}

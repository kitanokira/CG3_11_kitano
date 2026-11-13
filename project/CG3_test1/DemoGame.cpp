#include "DemoGame.h"
#include "SceneFactory.h"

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

	Game::Update(); // 今のシーンのUpdate
}

#include "TestGame.h"
#include "SceneFactory.h"

void TestGame::Start() {
	// このゲーム用のシーン工場を、SceneManagerに渡す(以降、シーンは名前で呼び出せる)
	SceneManager::GetInstance()->SetSceneFactory(std::make_unique<SceneFactory>());
	// 最初のシーンを決める(初期化は、最初のUpdateで、SceneManagerが行う)
	SceneManager::GetInstance()->ChangeScene("TITLE");
}

void TestGame::Update() {
	//ESCキーで強制終了(ゲーム全体のことなので、TestGameに残す)
	if (Input::IsKeyTrigger(DIK_ESCAPE)) {
		RequestEnd();
	}

	Game::Update(); // 今のシーンのUpdate
}

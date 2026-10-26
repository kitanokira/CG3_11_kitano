#include "TestGame.h"
#include "GamePlayScene.h"

void TestGame::Start() {
	// 最初のシーンを決める(以降のUpdate / Draw / 終了処理は、Gameが行う)
	SetScene(std::make_unique<GamePlayScene>());
}

void TestGame::Update() {
	//ESCキーで強制終了(ゲーム全体のことなので、TestGameに残す)
	if (Input::IsKeyTrigger(DIK_ESCAPE)) {
		RequestEnd();
	}

	Game::Update(); // 今のシーンのUpdate
}

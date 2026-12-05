#include "AL4Game2.h"
#include "../SceneFactory.h"
#include "../Util/GameAssets.h"

void AL4Game2::Start() {
	// ゲームのアセットを、最初のシーンを作る前に、全部読み込む
	GameAssets::LoadAll();

	// このゲーム用のシーン工場を、SceneManagerに渡す(以降、シーンは名前で呼び出せる)
	SceneManager::GetInstance()->SetSceneFactory(std::make_unique<SceneFactory>());
	// 最初のシーンを決める(初期化は、最初のUpdateで、SceneManagerが行う)
	SceneManager::GetInstance()->ChangeScene("TITLE");
}

void AL4Game2::Update() {
	// ESCキーで終了(ゲーム全体のことなので、ここに置く)
	if (Input::IsKeyTrigger(DIK_ESCAPE)) {
		RequestEnd();
	}

	Game::Update(); // 今のシーンのUpdate
}

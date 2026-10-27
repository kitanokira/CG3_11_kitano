#include"SceneManager.h"
#include"TitleScene.h"
#include"GameScene.h"
#include"ResultScene.h"
#include"../Asset/GameResources.h"
#include"../Asset/GameAudio.h"
#include"../Effect/GameEffect.h"

void  SceneManager::Initialize() {
	// 素材を全部読み込む(シーンの Initialize より先に行う)
	GameResources::LoadAll();
	GameAudio::LoadAll();

	GameEffects::Initialize();

	// 最初のシーンを生成（タイトルシーンから開始する）
	currentScene_ = new TitleScene();
	currentScene_->Initialize();

#ifdef USE_IMGUI

	delete currentScene_;
	currentScene_ = nullptr;

	currentScene_ = new TitleScene();
	currentScene_->Initialize();
#endif // _DEBUG

}


void SceneManager::Update() {
	// シーンの切り替え
	ChangeScene();

	// 現在のシーンを更新
	currentScene_->Update();
}


void   SceneManager::Draw() {
	currentScene_->Draw();
}


void SceneManager::ChangeScene() {
	if (currentScene_->IsFinished()) {
		// 次のシーンを取得
		SceneID nextSceneID = currentScene_->GetNextScene();
		// 現在のシーンを解放
		delete currentScene_;
		currentScene_ = nullptr;
		// 次のシーンを生成
		switch (nextSceneID) {
		case SceneID::kTitle:
			currentScene_ = new TitleScene();
			break;
		case SceneID::kGame:
			currentScene_ = new GameScene();
			break;
		case SceneID::kResult:
			currentScene_ = new ResultScene();
			break;
		default:
			// 想定外の値が来た場合は、ひとまずタイトルに戻しておく
			currentScene_ = new TitleScene();
			break;
		}

		// 対応するcaseがなければcurrentScene_はnullptrのままなので、落ちないように念のためガードしておく
		if (currentScene_) {
			currentScene_->Initialize();
		}

	}
}


void   SceneManager::Finalize() {
	if (currentScene_) {
		// 解放
		delete currentScene_;
		currentScene_ = nullptr;
	}
}
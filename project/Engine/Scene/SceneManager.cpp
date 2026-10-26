#include "SceneManager.h"
#include <cassert>

std::unique_ptr<SceneManager> SceneManager::sInstance_ = nullptr;

SceneManager* SceneManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<SceneManager>(new SceneManager());
	}
	return sInstance_.get();
}

void SceneManager::Terminate() {
	sInstance_.reset();
}

SceneManager::~SceneManager() {
	if (scene_) {
		scene_->Finalize();
	}
}

void SceneManager::ChangeScene(const std::string& sceneName) {
	assert(sceneFactory_ && "SetSceneFactoryを先に呼ぶこと");
	// 工場に作らせて、予約する(切り替えは、次のUpdateの頭)
	nextScene_ = sceneFactory_->CreateScene(sceneName);
}

void SceneManager::Update() {
	// 次のシーンの予約があれば、切り替える
	if (nextScene_) {
		// 旧シーンの終了(解放は、下の代入で、unique_ptrが自動で行う)
		if (scene_) {
			scene_->Finalize();
		}
		scene_ = std::move(nextScene_);   // 入れ替え(moveしたnextScene_は空になる)
		scene_->Initialize();             // 新シーンの初期化
	}

	if (scene_) {
		scene_->Update();
	}
}

void SceneManager::Draw() {
	if (scene_) {
		scene_->Draw();
	}
}

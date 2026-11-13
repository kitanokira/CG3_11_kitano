#include "SceneManager.h"
#include <cassert>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

std::unique_ptr<SceneManager> SceneManager::sInstance_ = nullptr;

SceneManager* SceneManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<SceneManager>(ConstructorKey());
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
	nextSceneName_ = sceneName;
}

void SceneManager::Update() {
	// 次のシーンの予約があれば、切り替える
	if (nextScene_) {
		// 旧シーンの終了(解放は、下の代入で、unique_ptrが自動で行う)
		if (scene_) {
			scene_->Finalize();
		}
		scene_ = std::move(nextScene_);   // 入れ替え(moveしたnextScene_は空になる)
		currentSceneName_ = std::move(nextSceneName_);
		nextSceneName_.clear();           // moveしたあとの中身は決まっていないので、空にしておく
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

void SceneManager::DrawImGui() {
#ifdef USE_IMGUI
	// 初回だけ、画面の右上に置く(シーンの窓と重ならないように。あとはドラッグで動かせる)
	ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x - 220.0f, 10.0f), ImGuiCond_FirstUseEver);
	ImGui::Begin("Scenes", nullptr, ImGuiWindowFlags_AlwaysAutoResize);   // 中身(シーン名の長さ)に合わせて、大きさを自動で変える

	ImGui::Text("Current: %s", currentSceneName_.c_str());

	if (sceneFactory_) {
		// 工場の一覧を、ボタンにする(ChangeSceneは予約だけなので、ここで呼んでも安全)
		for (size_t i = 0; i < sceneFactory_->GetSceneCount(); ++i) {
			const char* name = sceneFactory_->GetSceneName(i);
			if (ImGui::Button(name)) {
				ChangeScene(name);
			}
		}
	}

	ImGui::End();
#endif
}

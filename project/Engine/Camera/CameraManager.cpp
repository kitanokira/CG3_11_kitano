#include "CameraManager.h"
#include "Camera.h"
#include <cassert>

std::unique_ptr<CameraManager> CameraManager::sInstance_ = nullptr;

CameraManager* CameraManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<CameraManager>(new CameraManager());
	}
	return sInstance_.get();
}

void CameraManager::Terminate() {
	sInstance_.reset();
}

void CameraManager::Unregister(Camera* camera) {
	// Terminate済みなら、一覧ごと無くなっているので、何もしない(GetInstanceを呼ぶと、作り直してしまう)
	if (sInstance_ == nullptr) {
		return;
	}
	auto& cameras = sInstance_->cameras_;
	for (auto it = cameras.begin(); it != cameras.end();) {
		if (it->second == camera) {
			it = cameras.erase(it);
		}
		else {
			++it;
		}
	}
	// アクティブだったカメラが消えたら、アクティブなし(ダングリングポインタを残さない)
	if (sInstance_->activeCamera_ == camera) {
		sInstance_->activeCamera_ = nullptr;
	}
}

void CameraManager::Register(const std::string& name, Camera* camera) {
	assert(camera != nullptr);
	assert(cameras_.find(name) == cameras_.end() && "同じ名前のカメラが、2回登録された");
	cameras_[name] = camera;

	// 最初に登録したカメラは、自動でアクティブにする
	if (activeCamera_ == nullptr) {
		activeCamera_ = camera;
	}
}

void CameraManager::SetActiveCamera(const std::string& name) {
	const auto it = cameras_.find(name);
	assert(it != cameras_.end() && "未登録のカメラ名。先にRegisterを呼ぶこと");
	if (it == cameras_.end()) {
		return;
	}
	activeCamera_ = it->second;
}

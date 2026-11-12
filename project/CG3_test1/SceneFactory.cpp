#include "SceneFactory.h"
#include "InstancingScene.h"
#include "DemoScene.h"
#include <cassert>

std::unique_ptr<BaseScene> SceneFactory::CreateScene(const std::string& sceneName) {
	// 文字列と一致するシーンを生成して返す(具体的なシーンのincludeは、プロジェクト内でここだけ)
	if (sceneName == "INSTANCING") {
		return std::make_unique<InstancingScene>();
	}
	if (sceneName == "DEMO") {
		return std::make_unique<DemoScene>();
	}

	assert(false && "SceneFactory: 知らないシーン名");
	return nullptr;
}

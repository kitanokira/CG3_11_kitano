#include "SceneFactory.h"
#include "TitleScene.h"
#include "GamePlayScene.h"
#include <cassert>

std::unique_ptr<BaseScene> SceneFactory::CreateScene(const std::string& sceneName) {
	// 文字列と一致するシーンを生成して返す(具体的なシーンのincludeは、プロジェクト内でここだけ)
	if (sceneName == "TITLE") {
		return std::make_unique<TitleScene>();
	}
	if (sceneName == "GAMEPLAY") {
		return std::make_unique<GamePlayScene>();
	}

	assert(false && "SceneFactory: 知らないシーン名");
	return nullptr;
}

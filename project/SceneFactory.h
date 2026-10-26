#pragma once
#include "Scene/AbstractSceneFactory.h"

// このゲーム用のシーン工場(アプリ側)。具体的なシーンを知っているのは、ここだけ。
// 使えるシーン名: "TITLE" / "GAMEPLAY"
class SceneFactory : public AbstractSceneFactory {
public:
	// シーン名から、シーンを生成する(知らない名前ならassertで止める)
	std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) override;
};

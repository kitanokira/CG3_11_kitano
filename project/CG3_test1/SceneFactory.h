#pragma once
#include "Scene/AbstractSceneFactory.h"

// このアプリ用のシーン工場。具体的なシーンを知っているのは、ここだけ。
// 使えるシーン名: "INSTANCING"(必須要件) / "DEMO"(空の土台)
class SceneFactory : public AbstractSceneFactory {
public:
	// シーン名から、シーンを生成する(知らない名前ならassertで止める)
	std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) override;
};

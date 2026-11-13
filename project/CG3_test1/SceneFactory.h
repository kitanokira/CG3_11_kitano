#pragma once
#include "Scene/AbstractSceneFactory.h"

// このアプリ用のシーン工場。具体的なシーンを知っているのは、ここだけ。
// 使えるシーンは、SceneFactory.cppの登録表(kScenes)に書く: "INSTANCING"(必須要件) / "METEOR"(隕石の演出)
class SceneFactory : public AbstractSceneFactory {
public:
	// シーン名から、シーンを生成する(知らない名前ならassertで止める)
	std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) override;

	// 登録表のシーンの数と、index番目のシーン名(SceneManagerのScenes窓が使う)
	size_t GetSceneCount() const override;
	const char* GetSceneName(size_t index) const override;
};

#include "SceneFactory.h"
#include "InstancingScene.h"
#include "DemoScene.h"
#include "MeteorScene.h"
#include <cassert>
#include <iterator>

namespace {
	// シーンTを作って返す(登録表に「作り方」として入れるための、小さなテンプレート関数)
	template <class T>
	std::unique_ptr<BaseScene> Create() {
		return std::make_unique<T>();
	}

	// 登録表の1行(シーン名と、その作り方)
	struct SceneEntry {
		const char* name;                      // シーン名
		std::unique_ptr<BaseScene>(*create)(); // 作り方(関数ポインタ)
	};

	// シーンの登録表(具体的なシーンのincludeは、プロジェクト内でここだけ)。
	// シーンを足すときは、ここに1行足すだけ(CreateSceneもScenes窓も、この表を見る)
	const SceneEntry kScenes[] = {
		{ "INSTANCING", &Create<InstancingScene> },   // 必須要件(Instancingで板10枚)
		{ "METEOR",     &Create<MeteorScene> },       // 隕石の演出(第1の状態)
		{ "DEMO",       &Create<DemoScene> },         // 空の土台
	};
}

std::unique_ptr<BaseScene> SceneFactory::CreateScene(const std::string& sceneName) {
	// 登録表から、名前が一致するシーンを探して作る
	for (const SceneEntry& entry : kScenes) {
		if (sceneName == entry.name) {
			return entry.create();
		}
	}

	assert(false && "SceneFactory: 知らないシーン名");
	return nullptr;
}

size_t SceneFactory::GetSceneCount() const {
	return std::size(kScenes);
}

const char* SceneFactory::GetSceneName(size_t index) const {
	assert(index < std::size(kScenes) && "SceneFactory: indexが範囲外");
	return kScenes[index].name;
}

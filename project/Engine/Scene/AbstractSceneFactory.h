#pragma once
#include <memory>
#include <string>
#include "Scene/BaseScene.h"

// シーン工場の「約束事」(エンジン側)。純粋仮想関数だけなので、対になる.cppは不要。
// 具体的なシーンの作り方は、アプリ側が継承して書く(エンジンは、アプリのシーンを知らないままでいられる)。
class AbstractSceneFactory {
public:
	// 仮想デストラクタ(基底クラスのポインタ経由でdeleteされても、子のデストラクタが呼ばれるように)
	virtual ~AbstractSceneFactory() = default;

	// シーン名から、シーンを生成して返す(所有権はunique_ptrで受け渡すので、deleteを書く必要はない)
	virtual std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) = 0;
};

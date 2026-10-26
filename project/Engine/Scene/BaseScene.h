#pragma once

// シーンの基底クラス。「なんらかのシーン」という抽象的な型。
// 具体的なシーン(タイトル、ゲームプレイなど)は、アプリ側でこれを継承して作る。
// シーンの切り替えは、SceneManager::GetInstance()->SetNextScene(...)で依頼する。
class BaseScene {
public:
	virtual ~BaseScene() = default;

	virtual void Initialize() {}
	virtual void Finalize() {}

	// 純粋仮想関数: 必ず継承側で作ってもらう
	virtual void Update() = 0;
	virtual void Draw() = 0;
};

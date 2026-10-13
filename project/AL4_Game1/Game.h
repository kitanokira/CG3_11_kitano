#pragma once
#include <Engine.h>
#include"Scene/SceneManager.h"
#include<memory>

// ゲーム側の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
class AL4Game : public Game {
public:
	~AL4Game();

	// 最初に1回だけ: 読み込みと生成
	void Start() override;

	// 毎フレーム: 更新
	void Update() override;

	void Draw() override;

private:

	std::unique_ptr<SceneManager> sceneManager_;
	
};

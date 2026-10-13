#pragma once
#include"BaseScene.h"

class SceneManager
{
public:
	void Initialize();
	void Update();
	void Draw();
	void Finalize();

	~SceneManager() {
		Finalize();
	}

private:
	void ChangeScene();

private:
	// シーン
	BaseScene* currentScene_ = nullptr;
};


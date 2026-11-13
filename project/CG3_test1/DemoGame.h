#pragma once
#include <Engine.h>

// このアプリ(ゲーム側)の入り口。最初のシーンを決めるだけで、
// 固有の処理は、シーンに任せる(仕事をさせすぎない)。
class DemoGame : public Game {
public:
	void Start() override;
	void Update() override;

private:
	// 操作説明の窓(画面の左下に、常に表示する)
	void DrawControlsImGui();
};

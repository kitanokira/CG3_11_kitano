#pragma once
#include <Engine.h>

// このアプリ(ゲーム側)の入り口。最初のシーンを決めるだけで、
// ゲーム固有の処理は、GamePlaySceneに任せる(仕事をさせすぎない)。
class TestGame : public Game {
public:
	void Start() override;
	void Update() override;
};

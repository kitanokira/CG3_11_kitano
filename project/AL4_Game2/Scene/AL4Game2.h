#pragma once
#include <Engine.h>

// このアプリ(ゲーム側)の入り口。最初のシーンを決めるだけで、
// ゲーム固有の処理は、シーンに任せる(仕事をさせすぎない)。
class AL4Game2 : public Game {
public:
	void Start() override;
	void Update() override;
};

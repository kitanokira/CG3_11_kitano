#pragma once
#include <Engine.h>

// タイトル画面(仮)。SPACE か Aボタンで、ゲームを始める
class TitleScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Camera camera_;   // 何も描かなくても、カメラが1台必要(ないと RenderSystem が assert で止まる)
};

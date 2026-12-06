#pragma once
#include <Engine.h>
#include <memory>
#include "../UI/TitleBubbles.h"

// タイトル画面(仮)。SPACE か Aボタンで、ゲームを始める
class TitleScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Camera camera_;   // 何も描かなくても、カメラが1台必要(ないと RenderSystem が assert で止まる)

	TitleBubbles bubbles_;                  // 下から上がっていく泡
	std::unique_ptr<Sprite> logo_;          // タイトルのロゴ(文字だけ)
	std::unique_ptr<Sprite> startButton_;   // 「START」のボタン
};

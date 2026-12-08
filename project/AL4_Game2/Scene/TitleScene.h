#pragma once
#include <Engine.h>
#include <memory>
#include "../UI/TitleBubbles.h"
#include "../Stage/TitleStage.h"

// タイトル画面。海と空を背景に船を浮かべ、その手前に、泡・ロゴ・ボタンを重ねる。SPACE か Aボタンで、ゲームを始める
class TitleScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	// 背景を映すカメラ
	// - 登録はシーンが行い、置く場所は stage_ が決める
	// - stage_ より先に宣言する(壊れる順は宣言の逆なので、stage_ が先に壊れ、借りているカメラが先に消えることがない)
	Camera camera_;

	TitleStage stage_;                      // 背景(海・空・太陽・船)
	TitleBubbles bubbles_;                  // 下から上がっていく泡
	std::unique_ptr<Sprite> logo_;          // タイトルのロゴ(文字だけ)
	std::unique_ptr<Sprite> startButton_;   // 「START」のボタン
};

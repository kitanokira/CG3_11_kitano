#pragma once
#include <Engine.h>
#include "GameResult.h"
#include "../UI/ScreenFade.h"
#include <memory>


// リザルト画面(仮)。クリアかゲームオーバーかを出し、SPACE か Aボタンで、タイトルへ戻る
class ResultScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Camera camera_;                          // 何も描かなくても、カメラが1台必要
	GameResult result_ = GameResult::Clear;  // 今回の結果(Initialize で受け取る)

	ScreenFade fade_;
	std::unique_ptr<Sprite> titleButton_;   // 「BACK TO TITLE」のボタン
};

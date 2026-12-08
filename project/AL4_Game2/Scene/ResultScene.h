#pragma once
#include <Engine.h>
#include "GameResult.h"
#include "../UI/ScreenFade.h"
#include "../Stage/ResultStage.h"
#include <memory>


// リザルト画面。結果に合わせた背景と演出を出し、SPACE か Aボタンで、タイトルへ戻る
// - 背景と演出は、結果ごとのクラス(ResultStage を継承したもの)に任せる。シーンは、どれを作るかを決めて呼ぶだけ
//   - クリア: ClearStage(海・船・倒したサメ・泡)
//   - ゲームオーバー: まだない(GameOverStage を作ったら、Initialize の1か所に足す)
class ResultScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	// 演出が終わったか(背景と演出がないとき = ゲームオーバーは、いつも終わっている扱い)
	bool IsStageReady() const {
		return !stage_ || stage_->IsReady();
	}

	// カメラ
	// - 何も描かなくても、カメラが1台必要
	// - stage_ より先に宣言する(壊れる順は宣言の逆なので、stage_ が先に壊れ、借りているカメラが先に消えることがない)
	Camera camera_;
	GameResult result_ = GameResult::Clear;  // 今回の結果(Initialize で受け取る)

	// 結果ごとの背景と演出(Initialize で、結果を見て1つだけ作る。まだないものは nullptr のまま)
	std::unique_ptr<ResultStage> stage_;

	ScreenFade fade_;
	std::unique_ptr<Sprite> titleButton_;   // 「BACK TO TITLE」のボタン
};

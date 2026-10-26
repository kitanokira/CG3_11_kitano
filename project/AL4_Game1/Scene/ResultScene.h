#pragma once
#include<Engine.h>
#include"BaseScene.h"
#include"../UI/NumberDisplay.h"
#include"../Timer/Timer.h"
#include"../UI/UIImage.h"
#include"../Sky/SkyDome.h"

class ResultScene : public BaseScene
{
public:
	ResultScene();
	~ResultScene() override;

	// 初期化
	void Initialize() override;

	// 更新
	void Update() override;

	// 描画
	void Draw() override;

	// 遷移演出まで含めてすべて終わったら true を返す(=シーン終了)
	bool IsFinished() const override;

	// 次のシーン（常に GameScene）を返す
	SceneID GetNextScene() const override;

private:
	// シーン終了(=ゲームシーンへ遷移)フラグ。
	// 遷移演出(transition_)がすべて終わった瞬間にtrueになる。
	bool finished_ = false;

	Camera camera_;

	SceneID nextScene_ = SceneID::kTitle;

	// ----- スコアが 0 から増えていく演出 -----
	static constexpr float kCountUpTime = 2.0f;   // 0 から合計スコアまで増えるのにかける時間(秒)

	NumberDisplay scoreDisplay_;   // 大きく出すスコア
	Timer countTimer_;             // 増え始めてからの時間(終わったら、増え終わった印になる)

	// ----- 「SCORE」の文字と、メニュー -----
	enum class MenuItem { kRestart, kToTitle };   // 並んでいる順(左から)

	UIImage scoreLabel_;    // 数字の上の「SCORE」
	UIImage restartImage_;  // メニュー: もう一度(左)
	UIImage titleImage_;    // メニュー: タイトルへ(右)
	MenuItem selected_ = MenuItem::kRestart;   // いま選んでいる項目(最初は「もう一度」)
	float menuTime_ = 0.0f;                    // 脈打つ動きに使う時間

	SkyDome skyDome_;                          // 背景の天球(ゆっくり回る)
};

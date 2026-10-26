#pragma once
#include "BaseScene.h"
#include<Engine.h>
#include <memory>
#include "../Apple/AppleRain.h"
#include "../Sky/SkyDome.h"
#include "../UI/UIImage.h"

class TitleScene : public BaseScene {
public:
	~TitleScene() override;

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
	

private:
	// シーン終了(=ゲームシーンへ遷移)フラグ。
	// 遷移演出(transition_)がすべて終わった瞬間にtrueになる。
	bool finished_ = false;
	//各シーンカメラ一つ
	Camera camera_;

	SkyDome skyDome_;       // 背景の天球(ゆっくり回る)
	AppleRain appleRain_;   // 画面に降り続けるリンゴ(見た目だけ)

	SceneID nextScene_ = SceneID::kGame;  // 次のシーン

	enum class MenuItem { kStart, kHowTo };   // 並んでいる順(上から)

	UIImage logo_;          // タイトルのロゴ
	UIImage startImage_;    // メニュー: はじめる(上)
	UIImage howToImage_;    // メニュー: せつめい(下)
	MenuItem selected_ = MenuItem::kStart;   // いま選んでいる項目(最初は「はじめる」)
	float menuTime_ = 0.0f;                  // 脈打つ動きに使う時間

	// 説明画面(「せつめい」を選ぶと出る)
	int howToPage_ = 0;     // 0: 出していない、1: 1枚目、2: 2枚目
	UIImage howToPage1_;    // 説明の1枚目(画面いっぱい)
	UIImage howToPage2_;    // 説明の2枚目(画面いっぱい)

};
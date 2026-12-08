#pragma once
#include "Gauge.h"
#include "DigitText.h"
#include "ChainPopup.h"
#include <vector>

class Player;
class Boss;

// プレイ画面の UI。
// - ボスの HP(上の真ん中。ボスがいる間だけ出す)
// - プレイヤーの HP(左下)
// - 針のインターバル(左下、HP の下。満タン = 撃てる)
// - 操作説明(右下。泡と針の撃ち方。ずっと出す)
// - 連鎖数(目標数の下。2連鎖以上したときだけ、少しの間出す)
// シーンは Initialize / Update / Draw と、連鎖したときの ShowChain を呼ぶだけ。割合の計算は、このクラスが行う
class PlayHud {
public:
	// 最初に1回だけ: 画像を読み込んで、ゲージを作る
	void Initialize();

	// 毎フレーム: プレイヤーとボスの状態から、ゲージの量を決める。連鎖数の表示の時間も進める
	void Update(float deltaTime, const Player& player, const Boss& boss,int killCount);

	// 連鎖が起きたことを知らせる(泡を割ったときに、シーンが連鎖数を渡す)
	void ShowChain(int chainCount) {
		chainPopup_.Show(chainCount);
	}

	// 毎フレーム: 描く注文を出す(シーンの Draw から呼ぶ)
	void Draw();

private:

	//倒した敵意を[3/10]の形に並べなおす
	void LayoutKillCounter(int killCount);

	Gauge bossHp_;                     // ボスの HP
	Gauge playerHp_;                   // プレイヤーの HP
	Gauge needle_;                     // 針のインターバル
	std::unique_ptr<Sprite> hpLabel_;  // 「HP」の文字(中身より後に描いて、隠れないようにする)
	std::vector<std::unique_ptr<Sprite>> controlGuide_;   // 右下の操作説明(アイコンと文字。動かさないので、まとめて持つ)

	bool isBossVisible_ = false;       // ボスの HP を出すか(出現していて、まだ倒されていない間だけ)

	std::unique_ptr<Sprite> counterLabel_;//目標数画像
	DigitText counterDigits_;  //数字と/(例: 「3/10」)
	int shownKillCount_ = -1;  //今出している数
	bool isCounterVisible_ = false;//数を出すか?(ボスが出るまで)

	ChainPopup chainPopup_;    // 連鎖数(「3連鎖!」)
};

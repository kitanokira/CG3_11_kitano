#pragma once
#include "DigitText.h"
#include <Engine.h>
#include <memory>

// 連鎖数の表示(「3連鎖!」)。
// - 泡を割って2連鎖以上したときに、画面の上のほうに弾んで出て、少しして透明になって消える
// - 連鎖が多いほど、大きく、派手な色になる(値は GameConfig.h の UiConfig::kChain〜)
// - 出ている途中で次の連鎖が来たら、最初から弾ませ直す
// - 自分の仕事は、出し方(大きさ・色・濃さ)を決めることだけ。いつ出すかは、PlayHud::ShowChain を通してシーンが知らせる
class ChainPopup {
public:
	// 最初に1回だけ: 数字と「連鎖!」のスプライトを作る(画像は GameAssets から取り出す)
	void Initialize();

	// 連鎖が起きたことを知らせる
	// - UiConfig::kChainMinCount より少ない連鎖は、何も出さない
	void Show(int chainCount);

	// 毎フレーム: 時間を進めて、大きさと濃さを決める
	void Update(float deltaTime);

	// 毎フレーム: 描く注文を出す(出ていないときは、何もしない)
	void Draw();

private:
	// 数字と「連鎖!」を、真ん中をそろえて並べる
	// - scale: 今の大きさの倍率(弾む動き × 連鎖数による大きさ)
	void Layout(float scale);

	DigitText digits_;                     // 連鎖数(例: 「3」)
	std::unique_ptr<Sprite> label_;        // 「連鎖!」の文字
	Vector2 labelSize_ = {};               // 「連鎖!」の、ふだんの画面での大きさ
	Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };   // 連鎖数で決めた色(濃さはこの α に掛ける)
	float sizeRate_ = 1.0f;                // 連鎖数で決めた大きさの倍率
	float timer_ = 0.0f;                   // Show からの経過秒
	bool isVisible_ = false;               // 出ているか
};

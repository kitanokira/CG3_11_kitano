#pragma once
#include "Math/Vector.h"

// 海の背景(Stage/SeaStage)の調整用の値(GameConfig.h から分けた。プレイヤーの Player/PlayerConfig.h と同じ形)
// - SeaStageSettings: 場面ごとに変える値の入れ物。場面ごとの値は、場面ごとの namespace に kSettings として置く
// - SeaStageConfig: どの場面でも同じ値
// - 場面を足すときは、namespace を1つ足して kSettings を書く(例: ゲームオーバー)

// ── 海の背景(SeaStage)の、場面ごとに変える値 ──
// - タイトルとリザルト(クリア)で、同じ SeaStage を使い、この値だけを変える
//   (Unity で、同じ Prefab を置いて、Inspector の値だけを変えるのと同じ考え方)
// - 値は、場面ごとの namespace に kSettings として置く(例: TitleStageConfig::kSettings)
struct SeaStageSettings {
	Vector3 cameraPosition;   // カメラの位置
	float cameraPitch;        // 下を向く角度(ラジアン)。プラス = 下を向く。大きくすると、水平線が画面の上へ上がる
	Vector3 boatPosition;     // 船を置く位置
	float boatYaw;            // 船の向き(ラジアン)。0 = 奥(+Z)、1.57(π/2)= 右
	float boatSailSpeed;      // 船が前へ進む速さ(1秒に進む距離)。0 = その場に浮いたまま
	Vector3 sunPosition;      // 太陽の位置(y = 0 なら、下半分は海に隠れる)
};

// ── 海の背景で、どの場面でも同じ値 ──
namespace SeaStageConfig {
	// カメラ
	inline constexpr float kCameraFovY = 0.6f;         // 縦の画角(ラジアン。0.6 ≒ 34度)。エンジンの初期値 0.45 より広くして、海を広く見せる
	inline constexpr float kCameraFarClip = 2000.0f;   // これより遠くは描かない(水面の端の 1000 より遠く)

	// 海
	// - 水面の板の大きさ(中心から端まで)
	// - 板の端は、水平線から 4 ÷ 1000 = 0.004 ラジアンだけ下に見える(カメラの高さ 4 のとき。画面で約 5 ピクセル)。小さくすると、板の端と水平線の間に、空のすき間が広がる
	inline constexpr float kWaterHalfSize = 1000.0f;

	// ライト(光が進む向き。ゲーム中と同じ。ななめ上から奥へ進むので、カメラから見える船の面が明るくなる)
	inline constexpr Vector3 kLightDirection = { 0.3f, -1.0f, 0.4f };

	// 船の大きさの倍率(1 倍だと、画面で小さすぎるので)
	inline constexpr float kBoatScale = 1.8f;

	// 船のゆれ(波に浮いている感じ)。どれも sin で、真ん中から片側への幅
	// - 速さは、1秒に進む角度(ラジアン)。2π ≒ 6.28 進むと1往復(例: 1.6 → 6.28 ÷ 1.6 ≒ 4秒で1往復)
	// - 3つの速さを少しずつ変えて、上下・左右・前後が、そろって動かないようにする(そろうと、機械っぽく見える)
	inline constexpr float kBobHeight = 0.1f;     // 上下の幅(ワールドの単位)
	inline constexpr float kBobSpeed = 1.6f;
	inline constexpr float kRollAngle = 0.06f;    // 左右の傾きの幅(ラジアン。0.06 ≒ 3.4度)
	inline constexpr float kRollSpeed = 1.1f;
	inline constexpr float kPitchAngle = 0.03f;   // 前後の傾きの幅(ラジアン。0.03 ≒ 1.7度)
	inline constexpr float kPitchSpeed = 1.3f;

	// 太陽(泡の球を大きくして、黄色に塗る)
	inline constexpr float kSunRadius = 30.0f;                          // 半径(泡のモデルは半径 1 なので、拡大率 = 半径)
	inline constexpr Vector4 kSunColor = { 1.0f, 0.85f, 0.4f, 1.0f };   // 黄色。α = 1 なので不透明
}

// ── タイトルの背景の置き方 ──
// - カメラを水面の近く(高さ 4)に置き、+Z(奥)を向いて、少しだけ下を見る
// - 画面での位置(1280 × 720 の座標)は、今の値で計算した、おおよその場所
//   - 水平線: 上から約 200(ロゴの後ろ)
//   - 船: 左下の (360, 577) あたり(START ボタンの左)
//   - 太陽: (668, 218) あたり、半径 約 140(ロゴの「バブル」の後ろ)
namespace TitleStageConfig {
	inline constexpr SeaStageSettings kSettings = {
		.cameraPosition = { 0.0f, 4.0f, 0.0f },   // 水面(y = 0)から 4 だけ上
		.cameraPitch = 0.137f,                    // 0.137 ≒ 7.8度
		.boatPosition = { -3.0f, 0.0f, 12.0f },   // カメラから奥へ 12、左へ 3
		.boatYaw = 1.2f,                          // 右を向いて少し奥へ向く(横から少しななめに見える)
		.boatSailSpeed = 0.0f,                    // タイトルでは進まない
		.sunPosition = { 6.0f, 0.0f, 250.0f },    // 遠くの水平線の上
	};
}

// ── クリア画面の背景の置き方(ClearStage) ──
// - カメラはタイトルと同じ(水平線が、上から約 200)
// - 画面での位置(1280 × 720 の座標)は、今の値で計算した、おおよその場所
//   - 小舟: 左寄りの (474, 525) あたりから出発し、右奥へ進んでいく(戦いを終えて帰っていく)
//   - サメ: 左奥の (250, 393) あたりで、腹を上にして浮かぶ
namespace ClearStageConfig {
	inline constexpr SeaStageSettings kSettings = {
		.cameraPosition = { 0.0f, 4.0f, 0.0f },   // タイトルと同じ
		.cameraPitch = 0.137f,                    // タイトルと同じ
		.boatPosition = { -2.0f, 0.0f, 14.0f },   // カメラから奥へ 14、左へ 2
		.boatYaw = 0.6f,                          // 右奥へ向く(0 = 奥、1.57 = 右)
		.boatSailSpeed = 1.0f,                    // 1秒に 1 進む(例: 10秒で 10 進み、だいぶ小さく見える)
		.sunPosition = { 0.0f, 0.0f, 250.0f },    // 真ん中の水平線
	};

	// 倒したサメ
	inline constexpr Vector3 kDefeatedBossPosition = { -8.0f, 0.0f, 24.0f };   // カメラから奥へ 24、左へ 8(船は右へ進むので、反対側に置き、重ならないようにする)
	inline constexpr float kDefeatedBossYaw = 0.8f;        // 向き(ラジアン)。プラス = 右を向く(画面の内側を向けて、横から見せる)
	inline constexpr float kDefeatedBossBobDelay = 1.0f;   // 上下のゆれを、船から何秒ずらすか

	// ロゴ「ゲームクリア!」(PopLogo。待ってから弾んで出る。止まったら、ボタンが出る)
	inline constexpr Vector2 kLogoPosition = { 640.0f, 180.0f };   // 太陽の前(画面の上の方の真ん中)
	inline constexpr float kLogoDelay = 0.5f;     // 出るまで待つ秒(フェードで明るくなるのと同じ 0.5秒)
	inline constexpr float kLogoPopTime = 0.5f;   // 弾んで止まるまでの秒(例: 待つ 0.5 + 弾む 0.5 → 1秒でボタンが出る)
}

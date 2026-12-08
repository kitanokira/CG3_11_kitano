#pragma once
#include "Math/Vector.h"
#include "../Util/GameAssets.h"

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
	TextureId skyTexture = TextureId::SkyBackground;   // 空の画像(水面の映り込みにも使う)。書かなければ、昼の空
	float boatPitch = 0.0f;        // 船の前後の傾き(ラジアン。X の回転)。プラス = 船首が下がる。書かなければ 0 = まっすぐ
	float boatSinkDepth = 0.0f;    // 船を沈める深さ(ワールドの単位)。書かなければ 0 = 沈まない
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

// ── ゲームオーバー画面の背景の置き方(GameOverStage) ──
// - カメラはタイトルと同じ(水平線が、上から約 200)
// - 空は夕焼け。太陽は水平線に沈みかけ
// - 小舟は止まったまま、船尾を下げて沈みかけ、そのまわりをサメが回る(負けて、逃げられない)
namespace GameOverStageConfig {
	inline constexpr SeaStageSettings kSettings = {
		.cameraPosition = { 0.0f, 4.0f, 0.0f },   // タイトルと同じ
		.cameraPitch = 0.137f,                    // タイトルと同じ
		.boatPosition = { 0.0f, 0.0f, 18.0f },    // 画面の真ん中、カメラから奥へ 18(サメが手前を通っても、大きくなりすぎない距離)
		.boatYaw = 1.2f,                          // 右を向いて少し奥へ向く(横から少しななめに見える)
		.boatSailSpeed = 0.0f,                    // 進まない
		.sunPosition = { 0.0f, -18.0f, 250.0f },  // 半径 30 のうち、上の 12 だけが水平線から出る(沈みかけ)
		.skyTexture = TextureId::SunsetSky,       // 夕焼けの空
		.boatPitch = -0.785f,                     // -0.785 ≒ -π/4 = -45度。船尾を下げて(船首を上げて)、沈みかけに見せる
		.boatSinkDepth = 0.4f,                    // 0.4 だけ沈める(船尾が水に入る)
	};

	// 船のまわりを回るサメ
	// - 回る中心 = 船の位置(kSettings.boatPosition)
	// - 1周の秒 = 2π ÷ 速さ(例: 0.5 → 6.28 ÷ 0.5 ≒ 12.6秒で1周)
	inline constexpr float kSharkCircleRadius = 5.0f;   // 船からの距離(例: 船が奥 18 なら、サメはカメラから 13 ～ 23 の間を回る。大きいと、手前を通るときに画面の下をふさぐ)
	inline constexpr float kSharkCircleSpeed = 0.5f;    // 1秒に回る角度(ラジアン)。プラス = 上から見て時計回り
	inline constexpr float kSharkStartAngle = 2.5f;     // 最初の角度(ラジアン)。0 = 船の奥、π ≒ 3.14 = 船の手前。2.5 = 手前の右寄りから出る
	inline constexpr float kSharkDepth = -0.6f;         // 高さ。マイナス = 体を少し沈めて、背中だけ出す(泳いでいる感じ)

	// ロゴ「ゲームオーバー」(PopLogo。待ってから弾んで出る。止まったら、ボタンが出る)
	inline constexpr Vector2 kLogoPosition = { 640.0f, 180.0f };   // 画面の上の方の真ん中(クリアと同じ)
	inline constexpr float kLogoDelay = 0.8f;     // 出るまで待つ秒(クリアより少し長く、サメを見せてから出す)
	inline constexpr float kLogoPopTime = 0.5f;   // 弾んで止まるまでの秒(例: 待つ 0.8 + 弾む 0.5 → 1.3秒でボタンが出る)
}

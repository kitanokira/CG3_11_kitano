#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <numbers>
#include"Math/Vector.h"

// ゲームの調整用の値を、1か所にまとめたファイル(仕様書の「12. 仮仕様・調整可能な項目」)。
// ここの数字を変えるだけで、ゲームのバランスを調整できる。今の値は、どれも仮の値。
// 単位: 時間 = 秒 / 長さ = ワールドの単位 / 速さ = 1秒に進む長さ

// このゲームのアセット(モデルなど)への相対パスを組み立てる(作業フォルダ基準)
// 例: GetAssetPath("Model/Boat/boat.obj") → "AL4_Game2/Asset/Model/Boat/boat.obj"
inline std::string GetAssetPath(const std::string& relativePath) {
	return "AL4_Game2/Asset/" + relativePath;
}

// ── 舞台(海面) ──
namespace FieldConfig {
	inline constexpr float kHalfSize = 50.0f;        // プレイヤーが動ける範囲(中心から端まで。±X, ±Z)
	inline constexpr float kWaterMargin = 30.0f;     // 動ける範囲の外に、水面をどれだけ広げるか(カメラに映る分)
	inline constexpr float kWaterHalfSize = kHalfSize + kWaterMargin;  // 水面の板の大きさ(動ける範囲 + 余白)
	inline constexpr float kShotHeight = 0.5f;       // 弾(泡弾・針)が飛ぶ高さ
}

// ── 動ける範囲の周りの岩(見た目だけ。当たり判定はない) ──
namespace RockConfig {
	inline constexpr float kOffset = 4.0f;          // 動ける範囲の端から、外へどれだけ離して並べるか(50 + 3 = 53 の線に並ぶ)
	inline constexpr float kOffsetJitter = 1.0f;    // 外向き・内向きのずれ(±。一直線に並ばないように)
	inline constexpr float kSpacing = 4.0f;         // 岩と岩の間隔(辺に沿って。実際は、すき間が空かないように少し狭くなる)
	inline constexpr float kMinScale = 1.8f;        // 岩の大きさ(モデルは半径およそ 1 なので、拡大率 ≒ 半径)
	inline constexpr float kMaxScale = 3.0f;
	inline constexpr float kMinHeightRate = 0.8f;   // 縦だけに掛ける倍率(背の低い岩)
	inline constexpr float kMaxHeightRate = 1.4f;   // 背の高い岩
}

// ── カメラ(見下ろし。プレイヤーを追いかける) ──
namespace CameraConfig {
	inline constexpr float kHeight = 40.0f;   // プレイヤーから、どれだけ上に置くか
	inline constexpr float kBack = 22.0f;     // プレイヤーからどれだけ後ろに置くか
	inline constexpr float kFarClip = 200.0f; // これより遠くは描かない
	inline constexpr float kFollowResponse = 2.5f; //船の向きに追いつく速さ
}

// ── プレイヤー(小舟) ── の値は Player/PlayerConfig.h

// ── 泡弾(敵を閉じ込める弾) ──
namespace BubbleShotConfig {
	inline constexpr float  kSpeed = 18.0f;     // 速さ
	inline constexpr float  kLifeTime = 2.0f;   // 何秒で消えるか(速さ × 時間 = 射程)
	inline constexpr float  kRadius = 0.4f;     // 見た目と当たり判定の半径
	inline constexpr size_t kPoolSize = 24;     // 同時に出せる数
}

// ── 針(泡を割る弾) ──
namespace NeedleConfig {
	inline constexpr float  kSpeed = 30.0f;     // 速さ
	inline constexpr float  kLifeTime = 1.5f;   // 何秒で消えるか
	inline constexpr float  kRadius = 0.25f;    // 当たり判定の半径
	inline constexpr float  kLength = 0.7f;     // 見た目の長さ(半分)
	inline constexpr float  kThickness = 0.08f; // 見た目の太さ(半分)
	inline constexpr size_t kPoolSize = 4;      // 同時に出せる数(クールタイムがあるので、少しで足りる)
}

// ── 泡(敵を閉じ込めている泡)と、その爆発 ──
namespace BubbleConfig {
	inline constexpr float kRadius = 1.4f;            // 見た目と当たり判定の半径
	inline constexpr float kFloatHeight = 0.5f;       // 閉じ込めた敵を、水面から浮かせる高さ
	inline constexpr float kExplosionRadius = 5.0f;   // 爆発の範囲(この中の敵にダメージ、この中の泡は連鎖)
	inline constexpr float kExplosionDamage = 2.0f;   // 爆発のダメージ(連鎖1回目の値)

	// 連鎖のダメージ倍率(1回目, 2回目, …)。これより多い連鎖は、最後の値を使う
	inline constexpr float kChainMultipliers[] = { 1.0f, 1.5f, 2.0f, 2.5f, 3.0f };

	// 爆発の範囲を、泡のまわりに表示する色
	inline constexpr Vector4 kRangeColor = { 1.0f, 0.9f, 0.3f, 0.15f };

	// 連鎖の演出(爆発の球・水しぶき・割れる音)
	// - ダメージは、針が当たったフレームに全部済ませる。演出だけを、起きた順に少しずつ遅らせて出す
	// - 音は、連鎖が進むほど高くする
	// - 例: 間隔 0.1・上げ幅 0.08 なら、3つ目の爆発は 0.2 秒後に、1.16 倍の高さで鳴る
	namespace ChainEffect {
		inline constexpr float kInterval = 0.1f;     // 1つ前の爆発から、次の爆発の演出までの秒
		inline constexpr float kPitchStep = 0.08f;   // 1つ進むごとに上げる、音の高さ(再生速度の倍率)
		inline constexpr float kMaxPitch = 1.8f;     // 音の高さの上限(エンジンは 2.0 倍まで。11 個目から上がらなくなる)
	}

	// 泡が割れたときの水しぶき(パーティクル)
	// - 割れた泡ごとに1回出す(連鎖すると、割れた泡の数だけ水しぶきが上がる)
	// - 動き: 上から見て円形に飛び散りながら上へ跳ね、重力で水面へ落ちる
	// - 見た目: 白 → 水色になりながら、透明になって消える(船の航跡と同じ色合い)
	namespace Splash {
		inline constexpr const char* kParticleGroup = "BubbleSplash";   // グループの名前
		inline constexpr const char* kTexture = "2D/particle.png";      // 粒の画像(エンジンの Resources)
		inline constexpr uint32_t kMaxParticles = 1024;                 // 同時にいられる粒の数(泡 16 個が一度に割れても足りるように: 16 × 40 = 640 に余裕を足した)
		inline constexpr uint32_t kCount = 40;                          // 泡1つで出す粒の数

		inline constexpr Vector3 kSpawnRange = { 0.8f, 0.2f, 0.8f };    // 出る位置のずれ(±。泡の大きさくらい)
		inline constexpr float kRadialSpeedMin = 2.0f;                  // 横へ飛び散る速さ
		inline constexpr float kRadialSpeedMax = 7.0f;
		inline constexpr float kUpSpeedMin = 4.0f;                      // 上へ跳ねる速さ
		inline constexpr float kUpSpeedMax = 10.0f;
		inline constexpr float kGravity = -22.0f;                       // 重力(毎秒、速さに足す)
		inline constexpr float kLifeTimeMin = 0.5f;                     // 寿命(秒)
		inline constexpr float kLifeTimeMax = 0.9f;
		inline constexpr float kStartSize = 0.9f;                       // 生まれたときの大きさ
		inline constexpr float kEndSize = 0.3f;                         // 消えるときの大きさ
		inline constexpr Vector4 kStartColor = { 1.0f, 1.0f, 1.0f, 0.95f };   // 白
		inline constexpr Vector4 kEndColor = { 0.5f, 0.8f, 1.0f, 0.0f };      // 水色で透明
	}
}

// ── 通常敵(魚) ──
namespace EnemyConfig {
	inline constexpr float  kMaxHp = 3.0f;             // HP(爆発1回の 2.0 では倒せない。連鎖するか、2回当てる)
	inline constexpr float  kMoveSpeed = 2.0f;         // プレイヤーへ近づく速さ
	inline constexpr float  kScale = 1.0f;             // 見た目の大きさ(魚のモデルを、何倍にして使うか)
	inline constexpr float  kRadius = 0.8f;            // 当たり判定の半径
	inline constexpr int    kContactDamage = 1;        // プレイヤーに触れたときのダメージ
	inline constexpr float  kSwimHeight = 0.05f;       // 泳いでいるときの高さ
	inline constexpr float  kCapturedSpinSpeed = 2.0f; // 泡の中で、もがいて回る速さ(1秒あたりのラジアン)
	inline constexpr size_t kPoolSize = 16;            // 用意しておく数(泡も、同じ数だけ用意する)
	inline constexpr size_t kMaxAlive = 10;            // 同時に出る数の上限
	inline constexpr float  kSpawnInterval = 1.2f;     // 出現の間隔
	inline constexpr float  kSpawnDistance = 24.0f;    // プレイヤーから、どれだけ離れた所に出すか(画面の外)

	//ノックバック
	inline constexpr float knockBackSpeed = 1.0f;      //ノックバック中の速度
	inline constexpr float knockBackTime = 3.0f;       //ノックバックする時間
}

// ── 演出 ──
namespace EffectConfig {
	inline constexpr float  kExplosionTime = 0.35f;        // 爆発の球が、広がって消えるまでの時間
	inline constexpr float  kExplosionStartScale = 0.2f;   // 爆発の球の、最初の大きさ(爆発の範囲に対する割合。ここから範囲いっぱいまで広がる)
	inline constexpr float  kExplosionStartAlpha = 0.6f;   // 爆発の球の、最初の濃さ(だんだん透明になる)
	inline constexpr size_t kExplosionPoolSize = 16;       // 同時に出せる数
}

// ── 範囲の表示(RangeIndicator) ──
namespace IndicatorConfig {
	inline constexpr float  kHeight = 0.02f;    // 表示する高さ(水面 y = 0 のすぐ上。水面と同じ高さだと、重なってちらつくため)
	inline constexpr size_t kMaxCircles = 24;   // 1フレームに出せる円の数(泡の数 16 に、余裕を足した)
	inline constexpr size_t kMaxLines = 16;     // 1フレームに出せる帯の数(水しぶき 5本 + 突進 1本に、余裕を足した)
}

// ── 狙い ──  
namespace AimConfig {
	inline constexpr float kPadAimDistance = 10.0f;   // パッドで狙うとき、狙う点を船からどれだけ先に置くか(向きだけ使うので、だいたいでよい)
}

// ── プレイ画面の UI ──
// - 画像は2倍サイズ(2560x1440 の画面用)で作り、kScale を掛けて表示する
// - 位置は 1280x720 の画面の座標(左上が原点。枠の左上を指す)
// - 色は、白い中身の画像に掛ける色(R, G, B, A)
namespace UiConfig {
	inline constexpr float kScale = 0.5f;   // 画像の表示倍率

	// ボスの HP(上の真ん中。枠 640 × 28 → 左端 = (1280 - 640) ÷ 2 = 320)
	inline constexpr Vector2 kBossHpPosition = { 320.0f, 24.0f };
	inline constexpr Vector4 kBossHpColor = { 1.0f, 0.32f, 0.28f, 1.0f };     // 赤

	// プレイヤーの HP(左下)
	inline constexpr Vector2 kPlayerHpPosition = { 24.0f, 628.0f };
	inline constexpr Vector4 kPlayerHpColor = { 0.35f, 0.85f, 1.0f, 1.0f };   // 水色
	inline constexpr Vector2 kHpLabelPosition = { 30.0f, 628.0f };           // 「HP」の文字(HP のゲージの左端に重ねる)

	// 針のインターバル(HP のすぐ下。HP の枠 628 + 36 = 664 から、8 空ける)
	inline constexpr Vector2 kNeedlePosition = { 24.0f, 672.0f };
	inline constexpr Vector4 kNeedleColor = { 1.0f, 0.85f, 0.3f, 1.0f };      // 黄色

	// 操作説明(右下。1行 = マウス・パッド・文字)
	// - 文字の右端 = 画面の右端から 24(1280 - 24 = 1256)。アンカー (1, 0.5) で置く
	// - パッドのアイコン(48 × 48)の真ん中 = 文字の左(1256 - 文字の幅 120 - すき間 8 - アイコンの半分 24 = 1104)
	// - マウスのアイコンは、その左(1104 - アイコン 48 - すき間 4 = 1052)
	inline constexpr float kGuideTextRightX = 1256.0f;
	inline constexpr float kGuidePadIconX = 1104.0f;
	inline constexpr float kGuideMouseIconX = 1052.0f;
	inline constexpr float kGuideBubbleY = 626.0f;   // 1行目(泡)の真ん中の高さ
	inline constexpr float kGuideNeedleY = 678.0f;   // 2行目(針)の真ん中の高さ(1行 = 52)

	// 画面の大きさ(左上が (0, 0)、右下が (1280, 720))
	inline constexpr float kScreenWidth = 1280.0f;
	inline constexpr float kScreenHeight = 720.0f;

	// タイトル・リザルト(位置は画像の真ん中。アンカー (0.5, 0.5) で置く)
	inline constexpr Vector2 kTitleLogoPosition = { 640.0f, 260.0f };   // ロゴ(画面の真ん中より少し上)
	inline constexpr Vector2 kButtonPosition = { 640.0f, 560.0f };      // START / BACK TO TITLE(下の方)

	// 目標の撃破数(上の真ん中。ボスが出るまで。ボスが出たら、同じ場所にボスの HP が出る)
	// - 「目標数：」と数字をまとめて、真ん中を (640, 40) にそろえる
	inline constexpr Vector2 kCounterCenter = { 640.0f, 40.0f };
	inline constexpr float kCounterDigitCellWidth = 56.0f;   //数字の画像の1マスの幅(元の画像のピクセル)
	inline constexpr float kCounterCharAdvance = 24.0f;      //画面上で、1文字ごとに右へ進む量(マス 28 より少し詰める)

	// 連鎖数の表示(「3連鎖!」。目標数の下に、2連鎖以上のときだけ弾んで出て、少しして消える)
	// - 数字と「連鎖!」をまとめて、真ん中を kChainCenter にそろえる
	inline constexpr Vector2 kChainCenter = { 640.0f, 120.0f };
	inline constexpr int   kChainMinCount = 2;          // この連鎖数から出す(1 = ふつうに1個割っただけなので出さない)
	inline constexpr float kChainPopTime = 0.25f;       // 0 から弾んで、止まるまでの秒
	inline constexpr float kChainShowTime = 1.2f;       // 出てから、消えきるまでの秒
	inline constexpr float kChainFadeTime = 0.3f;       // 最後のこの秒で、だんだん透明になる
	inline constexpr float kChainScalePerCount = 0.15f; // 1連鎖増えるごとに、大きくする割合(例: 4連鎖 → 1 + 0.15 × 2 = 1.3 倍)
	inline constexpr int   kChainMaxScaleCount = 6;     // これより多い連鎖は、この連鎖数の大きさで止める(画面からはみ出さないように)
	// 連鎖数ごとの色(2連鎖, 3連鎖, 4連鎖, 5連鎖以上)。多いほど、派手な色にする
	inline constexpr Vector4 kChainColors[] = {
		{ 1.0f, 1.0f, 1.0f, 1.0f },    // 白
		{ 1.0f, 0.95f, 0.35f, 1.0f },  // 黄
		{ 1.0f, 0.65f, 0.2f, 1.0f },   // 橙
		{ 1.0f, 0.35f, 0.45f, 1.0f },  // 赤
	};
}

// ── タイトルの泡 ──
// - 泡は下から上へ、1つずつ上がっていく。上へ出た泡は、下へ戻して使い回す
// - 泡ごとに「大きさの割合」(0 = いちばん小さい、1 = いちばん大きい)を1つ選び、大きさ・速さ・濃さを全部それで決める
//   (大きい泡ほど速く濃い = 手前、小さい泡ほど遅く薄い = 奥に見える)
namespace TitleBubbleConfig {
	inline constexpr size_t kCount = 16;            // 泡の数
	inline constexpr float kMinScale = 0.3f;        // 大きさの倍率。画面での大きさ 64 ピクセル(画像 128 × kScale 0.5)に掛ける(0.3 → 約 19 ピクセル)
	inline constexpr float kMaxScale = 1.0f;        // 1.0 → 64 ピクセル
	inline constexpr float kMinSpeed = 40.0f;       // 上がる速さ(1秒に何ピクセル)。いちばん小さい泡
	inline constexpr float kMaxSpeed = 120.0f;      // いちばん大きい泡(720 ÷ 120 = 6秒で、画面の下から上まで)
	inline constexpr float kMinAlpha = 0.4f;        // 濃さ(0 = 透明、1 = 画像のまま)。いちばん小さい泡
	inline constexpr float kMaxAlpha = 1.0f;        // いちばん大きい泡
	inline constexpr float kSwayWidth = 12.0f;      // 左右のゆれ幅(ピクセル。真ん中から片側へ)
	inline constexpr float kMinSwaySpeed = 1.5f;    // ゆれの速さ(1秒に進む角度。ラジアン。2π ≒ 6.28 進むと1往復)
	inline constexpr float kMaxSwaySpeed = 3.0f;
}

//終わりの演出(クリア・ゲームオーバー)。時間は全部、本当の秒(スローの影響を受けない)
namespace EndingConfig {
	inline constexpr float kSlowTimeScale = 0.3f;           // スローの間、物が動く速さの倍率(0.3 = いつもの3割の速さ)
	inline constexpr float kZoomRate = 0.5f;                // 寄りきったときの、カメラの距離の倍率(0.5 = いつもの半分の距離)
	inline constexpr float kZoomTime = 1.0f;                // 寄りきるまでの時間

	inline constexpr float kClearShakeTime = 1.5f;          // クリア: 揺れが強くなっていく時間(終わったら爆発)
	inline constexpr float kShakeStrength = 0.6f;           // クリア: 爆発の直前の、いちばん強い揺れの幅
	inline constexpr float kAfterExplosionTime = 1.2f;      // クリア: 爆発してから、フェードを始めるまで
	inline constexpr float kExplosionShakeStrength = 1.2f;  // クリア: 爆発した瞬間の揺れの幅(ここから収まっていく)

	inline constexpr float kGameOverSlowTime = 2.0f;        // 負け: スローで小舟を見せる時間

	inline constexpr float kFadeTime = 0.6f;                // 暗くなるまでの時間
	inline constexpr float kResultFadeInTime = 0.5f;        // リザルトが明るくなるまでの時間
}

// ── 海の背景(タイトル・リザルトの SeaStage) ── の値は Stage/StageConfig.h

#pragma once
#include <cstddef>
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
	inline constexpr float kHalfSize = 70.0f;        // プレイヤーが動ける範囲(中心から端まで。±X, ±Z)
	inline constexpr float kWaterHalfSize = 70.0f;   // 水面の板の大きさ(板の端が画面に入らないよう、動ける範囲より広くする)
	inline constexpr float kShotHeight = 0.5f;       // 弾(泡弾・針)が飛ぶ高さ
}

// ── カメラ(見下ろし。プレイヤーを追いかける) ──
namespace CameraConfig {
	inline constexpr float kHeight = 40.0f;   // プレイヤーから、どれだけ上に置くか
	inline constexpr float kBack = 22.0f;     // プレイヤーから、どれだけ手前(-Z)に置くか(0にすると、真上から見下ろす)
	inline constexpr float kFarClip = 200.0f; // これより遠くは描かない
}

// ── プレイヤー(小舟) ──
namespace PlayerConfig {
	inline constexpr int   kMaxHp = 5;                    // HP
	
	inline constexpr float kMaxSpeed = 8.0f;              // 前に進む最高の速さ(前の kMoveSpeed と同じ)
	inline constexpr float kAcceleration = 10.0f;         // 加速
	inline constexpr float kDeceleration = 4.0f;          // 何も押していないときの減速
	inline constexpr float kBrakeDeceleration = 16.0f;    // S(ブレーキ)の減速
	inline constexpr float kReverseSpeed = 3.0f;          // 後ろに下がる最高の速さ

	inline constexpr float kTurnSpeed = 110.0f * std::numbers::pi_v<float> / 180.0f;  // 旋回の速さ(1秒に 110度)
	inline constexpr float kMaxTilt = 15.0f * std::numbers::pi_v<float> / 180.0f;     // 旋回中の、いちばん大きい傾き(15度。最高速のとき)
	inline constexpr float kTiltResponse = 6.0f;          // 傾きが目標に近づく速さ

	inline constexpr float kRadius = 0.9f;                // 当たり判定の半径
	inline constexpr float kInvincibleTime = 1.5f;        // ダメージを受けたあと、無敵でいる時間
	inline constexpr float kBlinkPerSecond = 10.0f;       // 無敵の間、1秒に何回、表示と非表示が切り替わるか
	inline constexpr float kMuzzleOffset = 1.2f;          // 弾が出る位置(船の中心から、狙う方向へずらす長さ) 
	inline constexpr float kBubbleFireInterval = 0.25f;   // 泡弾の連射の間隔
	inline constexpr float kNeedleCooldown = 3.0f;        // 針のクールタイム
}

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

// ── 範囲の表示(RangeIndicator) ── 追加
namespace IndicatorConfig {
	inline constexpr float  kHeight = 0.02f;    // 表示する高さ(水面 y = 0 のすぐ上。水面と同じ高さだと、重なってちらつくため)
	inline constexpr size_t kMaxCircles = 24;   // 1フレームに出せる円の数(泡の数 16 に、余裕を足した)
	inline constexpr size_t kMaxLines = 16;     // 1フレームに出せる帯の数(水しぶき 5本 + 突進 1本に、余裕を足した)
}
#pragma once

// リンゴの数値(調整したいときは、ここを触る)
namespace AppleConfig {

	// ── 共通 ──
	//出現の間隔(秒)
	constexpr float kSpawnIntervalStart = 1.2f;
	constexpr float kSpawnIntervalEnd = 0.8f;

	//// 落下の速さ(1秒あたり)
	constexpr float kFallSpeedStart = 2.5f;
	constexpr float kFallSpeedEnd = 3.5f;

	constexpr float kSpawnY = 7.5f;         // 出現する高さ    
	constexpr float kRadius = 0.5f;        // 当たり判定(球)の半径。見た目の大きさにも使う

	// ── 出現の演出(大きくなる → 揺れる) ──
	constexpr float kGrowTime = 0.5f;       // 大きくなる時間(秒)
	constexpr float kShakeTime = 0.8f;      // 揺れる時間(秒)。仕様書は0.5〜1秒
	constexpr float kShakeAngle = 25.0f;    // 揺れの最大の傾き
	constexpr float kShakeCount = 4.0f;     // 揺れる往復の回数(整数にすると、終わりで元に戻る)

	// ── 終盤のラッシュ(最後は、稼ぎ時) ──
	constexpr float kRushStartProgress = 0.85f;  // プレイ時間の何%から始めるか
	constexpr float kRushSpawnInterval = 0.35f;
	constexpr float kRushRottenRate = 0.1f;

	// ── 通常リンゴ ──
	constexpr int kNormalScore = 100;       // 1個の点数(仮)

	// ── 腐ったリンゴ ──
	constexpr float kRottenRateStart = 0.2f;
	constexpr float kRottenRateEnd = 0.3f;     // 出現の割合(0.0〜1.0)
	constexpr float kStunTime = 0.5f;       // カゴで受けたときの硬直(秒)

	// ── 弾かれたとき ──
	constexpr float kBounceSpeedX = 3.0f;   // 横へ飛ぶ速さ
	constexpr float kBounceSpeedY = 4.0f;   // 上へ跳ねる速さ
	constexpr float kBounceGravity = 12.0f; // 落ちる加速


} // namespace AppleConfig
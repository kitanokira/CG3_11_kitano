#pragma once

// ゲーム全体で共有する数値(調整したいときは、ここだけを触る)
namespace GameConfig {

// ── 画面・地面 ──
inline float kAreaHalfWidth = 4.5f; // プレイエリアの左右の端(中心から)。
constexpr float kGroundY = -1.0f;      // 地面の高さ(リンゴの下端がここに着くと、地面に落ちたことになる)

// ── リンゴ ──
constexpr float kAppleSpawnY = 3.5f;         // 出現する高さ(画面の上の外)
constexpr float kAppleFallSpeed = 3.0f;      // 落下の速さ(1秒あたり)
constexpr float kAppleRadius = 0.25f;         // 当たり判定(球)の半径。見た目の大きさにも使う
constexpr float kAppleSpawnInterval = 1.0f;  // 出現の間隔(秒)

// ── スコア ──
constexpr int kNormalAppleScore = 100; // 通常リンゴ1個の点数(仮)

} // namespace GameConfig

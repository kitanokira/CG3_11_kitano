#pragma once

// ゲーム全体で共有する数値(調整したいときは、ここだけを触る)
namespace GameConfig {

// ── 画面・地面 ──
inline float kAreaHalfWidth = 8.0f; // プレイエリアの左右の端(中心から)。
constexpr float kGroundY = -1.0f;      // 地面の高さ(リンゴの下端がここに着くと、地面に落ちたことになる)

// ── 進行 ──
constexpr float kCountdownTime = 3.0f;  // 開始前のカウントダウン(秒)
constexpr float kPlayTime = 60.0f;      // 制限時間(秒)。60か90かは、遊んで決める
constexpr float kFinishTime = 3.0f;     // 「FINISH」を見せる時間(秒)

// ── フィーバー ──
constexpr float kFeverTime = 5.0f;                // 長さ(秒)
constexpr float kFeverScoreRate = 1.1f;           // スコア倍率
constexpr float kFeverPlayerSpeedScale = 1.15f;    // プレイヤーの移動速度の倍率
constexpr float kFeverWarningTime = 1.5f;         // 終わる何秒前から、予告するか

// ── スコア ── 
constexpr int kComboStep = 3;        // 何コンボごとに倍率が上がるか
constexpr float kComboBonus = 0.5f;   // 1段階ごとに足す倍率


} // namespace GameConfig

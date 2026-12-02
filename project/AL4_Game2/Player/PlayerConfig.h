#pragma once
#include "Math/Vector.h"
#include <numbers>

// プレイヤー(小舟)の調整用の値(GameConfig.h から分けた。ボスの Enemy/BossConfig.h と同じ形)
// 単位: 時間 = 秒 / 長さ = ワールドの単位 / 速さ = 1秒に進む長さ / 角度 = ラジアン
namespace PlayerConfig {
	inline constexpr int   kMaxHp = 10;                    // HP
	
	inline constexpr float kMaxSpeed = 8.0f;              // 前に進む最高の速さ(前の kMoveSpeed と同じ)
	inline constexpr float kAcceleration = 12.0f;         // 加速
	inline constexpr float kDeceleration = 4.0f;          // 何も押していないときの減速
	inline constexpr float kBrakeDeceleration = 16.0f;    // S(ブレーキ)の減速
	inline constexpr float kReverseSpeed = 5.0f;          // 後ろに下がる最高の速さ

	inline constexpr float kTurnSpeed = 120.0f * std::numbers::pi_v<float> / 180.0f;  // 旋回の速さ
	inline constexpr float kMaxTilt = 15.0f * std::numbers::pi_v<float> / 180.0f;     // 旋回中の、いちばん大きい傾き(15度。最高速のとき)
	inline constexpr float kTiltResponse = 6.0f;          // 傾きが目標に近づく速さ


	inline constexpr Vector3 kCannonOffset = { 0.0f,0.47f,0.45f };
	inline constexpr float kCannonMaxAngle = 45.0f * std::numbers::pi_v<float> / 180.0f;//船首から左右に回せる角度(45度)
	inline constexpr float kCannonTurnSpeed = 180.0f * std::numbers::pi_v<float> / 180.0f;//大砲が回る速さ
	inline constexpr float kMuzzleLength = 0.79f;// 回転の中心から砲口の先まで

	inline constexpr float kRadius = 0.9f;                // 当たり判定の半径
	inline constexpr float kInvincibleTime = 1.5f;        // ダメージを受けたあと、無敵でいる時間
	inline constexpr float kBlinkPerSecond = 10.0f;       // 無敵の間、1秒に何回、表示と非表示が切り替わるか
	inline constexpr float kBubbleFireInterval = 0.25f;   // 泡弾の連射の間隔
	inline constexpr float kNeedleCooldown = 3.0f;        // 針のクールタイム
}

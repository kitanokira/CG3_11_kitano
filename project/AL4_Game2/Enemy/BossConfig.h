#pragma once
#include"Math/Vector.h"

// ボス(巨大なサメ)の調整用の値
namespace BossConfig 
{
	//全体
	inline constexpr float kMaxHp = 40.0f; //Hp
	inline constexpr float kScale = 4.0f;  //  魚のモデルを、何倍にして使うか(サメのモデルができるまでの仮)
	inline constexpr float kRadius = 3.0f; //ボスの当たり判定
	inline constexpr int kContactDamage = 2;  //プレイヤーに触れたときのダメージ
	inline constexpr int kAppearKillCount = 10;//通常の敵何体倒したら、出現するか
	inline constexpr float kAppearDistance = 28.0f; //プレイヤーから、どれだけ離れたところにだすか

	//色
	inline constexpr Vector4 kBodyColor = { 0.45f, 0.55f, 0.65f, 1.0f };   // ふだんの色(サメらしい青灰色)
	inline constexpr Vector4 kWarningColor = { 1.0f, 0.3f, 0.3f, 1.0f };   // 攻撃の構え〜攻撃中の色(赤)

	// ── 追いかける(BossStateChase) ──
	namespace Chase {
		inline constexpr float kSpeed = 2.0f;   // プレイヤーへ近づく速さ
		inline constexpr float kTime = 3.0f;    // 追いかける時間(これが過ぎると、攻撃に移る)
	}

	// ── 突進(BossStateCharge) ──
	namespace Charge {
		inline constexpr float kWindupTime = 0.8f;    // 構え(止まって赤く光る時間。この間に、よけてもらう)
		inline constexpr float kSpeed = 18.0f;        // 突進の速さ
		inline constexpr float kDashTime = 0.8f;      // 突進する時間(速さ × 時間 = 突進の距離)
		inline constexpr float kRecoverTime = 1.0f;   // 突進のあとの隙(止まっている時間)
	}
}
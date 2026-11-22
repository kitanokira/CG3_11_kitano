#pragma once
#include "BossState.h"

// ボスの状態: 突進攻撃。攻撃の始まりから終わりまでを、このクラス1つで受け持つ。
//   ① 構え  : 入った瞬間にプレイヤーの方を向き、その向きのまま止まって、赤く光る(この間に、よけてもらう)
//   ② 突進  : 構えで向いた方向へ、まっすぐ高速で進む(プレイヤーは追わない)
//   ③ 隙    : 元の色に戻って、止まる(プレイヤーが反撃するチャンス)。終わったら、追いかけるに戻る

class BossStateCharge :public BossState
{
public:
	void Enter(Boss& boss, const Vector3& playerPosition) override;
	void Update(Boss& boss, float deltaTime, const Vector3& playerPosition) override;
	const char* GetName() const override;   // 段階ごとに名前が変わる(例: "Charge: Dash")

private:
	// 突進の中の段階(上から順に進む)
	enum class Phase {
		Windup,    // ① 構え
		Dash,      // ② 突進
		Recover,   // ③ 隙
	};

	// 次の段階に進む(段階と、その長さを決める)
	void StartPhase(Phase phase, float time);

	Phase phase_ = Phase::Windup;
	float timer_ = 0.0f;   // 今の段階が終わるまでの残り秒
};


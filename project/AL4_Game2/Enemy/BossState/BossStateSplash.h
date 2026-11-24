#pragma once
#include"BossState.h"

//ボスの状態: 水しぶき攻撃。攻撃の始まりから終わりまで
//   ① 構え  : 止まって、プレイヤーの方を向き続け、赤く光る(攻撃が来ることを知らせる)
//   ② 発射  : プレイヤーを狙って、水の弾を扇の形に撃つ。決めた回数だけ、間隔を空けてくり返す(1回ごとに狙い直す)
//   ③ 隙    : 元の色に戻って、止まる(プレイヤーが反撃するチャンス)。終わったら、追いかけるに戻る(次は突進)
// 弾は、ボスに「撃ちたい」と頼むだけ(Boss::RequestShot)。実際に撃つのは GamePlayScene。
class BossStateSplash: public BossState
{
public:

	void Enter(Boss& boss, const Vector3& playerPosition)override;

	void Update(Boss& boss,float deltaTime, const Vector3& playerPosition)override;

	const char* GetName()const override;    // 段階ごとに名前が変わる
private:
	// 水しぶきの中の段階(上から順に進む)
	enum class Phase {
		Windup,    // ① 構え
		Shoot,     // ② 発射
		Recover,   // ③ 隙
	};

	void StartPhase(Phase phase, float time);

	//プレイヤーの方を向き、次に撃つ弾の線を表示する
	void AimAndShowLines(Boss& boss,const Vector3& playerPosition);

	// 1回分の弾を、扇の形に撃つ(向きは AimAndShowLines で決めてあるので、表示した線と同じ向きに撃つ)
	void FireVolley(Boss& boss);

	Phase phase_ = Phase::Windup;
	float timer_ = 0.0f;     // 今の段階が終わるまでの残り秒(発射中は、次に撃つまでの残り秒)
	int volleysLeft_ = 0;    // あと何回撃つか
};


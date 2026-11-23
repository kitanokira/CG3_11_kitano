#pragma once
#include"BossState.h"

//ボスの状態: 追いかける
// 決めた時間だけプレイヤーを追いかけたら、攻撃(今は突進だけ)に移る。
class BossStateChase : public BossState{
public:
	enum class Attack {
		Charge,   // 突進(BossStateCharge)
		Splash,   // 水しぶき(BossStateSplash)
	};

	explicit BossStateChase(Attack nextAttack = Attack::Charge) : nextAttack_(nextAttack) {}
	void Enter(Boss& boss,const Vector3& playerPosition)override;

	void Update(Boss& boss,float deltaTime,const Vector3& playerPosition)override;

	const char* GetName()const override {return "Chase";}
private:
	float timer_ = 0.0f;
	Attack nextAttack_ = Attack::Charge;
};


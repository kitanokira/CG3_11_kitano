#pragma once
#include"BossState.h"

//ボスの状態: 追いかける
// 決めた時間だけプレイヤーを追いかけたら、攻撃(今は突進だけ)に移る。
class BossStateChase : public BossState{
public:
	void Enter(Boss& boss,const Vector3& playerPosition)override;

	void Update(Boss& boss,float deltaTime,const Vector3& PlayerPosition)override;

	const char* GetName()const override {return "Chase";}
private:
	float timer_ = 0.0f;

};


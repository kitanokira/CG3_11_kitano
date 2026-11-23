#include"BossStateChase.h"
#include"BossStateCharge.h"
#include"BossStateSplash.h"
#include"../Boss.h"
#include"../BossConfig.h"
#include"../../Util/GameUtil.h"

void BossStateChase::Enter([[maybe_unused]] Boss& boss, [[maybe_unused]] const Vector3& playerPosition) {
	timer_ = BossConfig::Chase::kTime;
}

void BossStateChase::Update(Boss& boss, float deltaTime, const Vector3& playerPosition) {
	//プレイヤーむかってゆっくり泳ぐ
	boss.MoveToward(playerPosition, BossConfig::Chase::kSpeed, deltaTime);

	// 時間が来たら、攻撃に移る
	GameUtil::CountDown(timer_, deltaTime);
	if (timer_ <= 0.0f) {
		switch (nextAttack_) {
		case Attack::Charge:
			boss.ChangeState(std::make_unique<BossStateCharge>());
			break;
		case Attack::Splash:
			boss.ChangeState(std::make_unique<BossStateSplash>());
			break;
		}
	}
}
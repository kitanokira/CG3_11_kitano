#include"BossStateChase.h"
#include"BossStateCharge.h"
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
		// TODO(段階2): 水しぶき攻撃ができたら、ここで、突進と水しぶきのどちらにするかを選ぶ
		boss.ChangeState(std::make_unique<BossStateCharge>());
	}
}
#include "BossStateSplash.h"
#include "BossStateChase.h"
#include "../Boss.h"
#include "../BossConfig.h"
#include "../../Util/GameUtil.h"

void BossStateSplash::Enter(Boss& boss,const Vector3& playerPosition) {
	//構えから
	StartPhase(Phase::Windup, BossConfig::Splash::kWindupTime);


	boss.FaceToward(playerPosition);

	// 赤く光って、攻撃が来ることを知らせる(撃ち終わるまで、この色のまま)
	boss.SetColor(BossConfig::kWarningColor);
}

void BossStateSplash::Update(Boss& boss,float deltaTime,const Vector3& playerPosition) {
	GameUtil::CountDown(timer_,deltaTime);

	switch (phase_) {
	case Phase::Windup:
		// ① 構え: 動かずに、プレイヤーの方を向き続ける(突進と違い、向きは撃つときに決める)
		boss.FaceToward(playerPosition);
		if (timer_ <= 0.0f) {
			volleysLeft_ = BossConfig::Splash::kVolleyCount;
			StartPhase(Phase::Shoot, 0.0f);   // 残り0秒 = 次のフレームで、すぐ1回目を撃つ
		}

		break;
	case Phase::Shoot:
		// ② 発射: 時間が来るたびに1回撃つ。決めた回数を撃ったら、隙に進む
		if (timer_ <= 0.0f) {
			FireVolley(boss, playerPosition);
			--volleysLeft_;
			if (volleysLeft_ > 0) {
				StartPhase(Phase::Shoot, BossConfig::Splash::kVolleyInterval);   // 次を撃つまで待つ
			}
			else {
				boss.SetColor(BossConfig::kBodyColor);   // 撃ち終わったので、元の色に戻す
				StartPhase(Phase::Recover, BossConfig::Splash::kRecoverTime);
			}
		}

		break;
	case Phase::Recover:
		// ③ 隙: 止まって待つ。終わったら、追いかけるに戻る(次は突進。水しぶきの状態は、ここで終わり)
		if (timer_ <= 0.0f) {
			boss.ChangeState(std::make_unique<BossStateChase>(BossStateChase::Attack::Charge));
		}
		break;
	default:
		break;
	}
}

const char* BossStateSplash::GetName() const {
	switch (phase_) {
	case Phase::Windup:  return "Splash: Windup";
	case Phase::Shoot:   return "Splash: Shoot";
	case Phase::Recover: return "Splash: Recover";
	}
	return "Splash"; // ここには来ない(switch で全部の段階を返している)
}

void BossStateSplash::StartPhase(Phase phase, float time) {
	phase_ = phase;
	timer_ = time;
}

void BossStateSplash::FireVolley(Boss& boss,const Vector3&playerPosition) {
	// 撃つたびに、プレイヤーを狙い直す(止まっていると当たり、横に動き続けると、よけられる)
	boss.FaceToward(playerPosition);

	const Vector3 mouth = boss.GetPosition() + boss.GetForward() * BossConfig::kRadius;

	// 扇の真ん中 = 今向いている方向。そこから、隣の弾との角度ずつ、左右にずらして並べる
	const float centerYaw = GameUtil::DirectionToYaw(boss.GetForward());
	const int count = BossConfig::Splash::kShotCount;
	const float middle = static_cast<float>(count - 1) * 0.5f;   // 真ん中の弾の番号(5発なら 2)

	for (int i = 0; i < count; ++i) {
		const float yaw = centerYaw + (static_cast<float>(i) - middle) * BossConfig::Splash::kShotAngleGap;
		boss.RequestShot(mouth, GameUtil::YawToDirection(yaw));
	}

}
#include "BossStateSplash.h"
#include "BossStateChase.h"
#include "../Boss.h"
#include "../BossConfig.h"
#include "../../Util/GameUtil.h"
#include "../../Util/GameSound.h"


namespace {
	Vector3 GetMouthPosition(const Boss& boss) {
		return boss.GetPosition() + boss.GetForward() * BossConfig::kRadius;
	}

	Vector3 GetShowDirection(const Boss& boss,int index) {
		const float centerYaw = GameUtil::DirectionToYaw(boss.GetForward());
		const float middle = static_cast<float>(BossConfig::Splash::kShotCount - 1) * 0.5f;// 真ん中の弾の番号(5発なら 2)
		const float yaw = centerYaw + (static_cast<float>(index) - middle) * BossConfig::Splash::kShotAngleGap;
		return GameUtil::YawToDirection(yaw);
	}
}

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

		AimAndShowLines(boss, playerPosition);
		// ① 構え: 動かずに、プレイヤーの方を向き続ける(突進と違い、向きは撃つときに決める)
		if (timer_ <= 0.0f) {
			volleysLeft_ = BossConfig::Splash::kVolleyCount;
			StartPhase(Phase::Shoot, 0.0f);   // 残り0秒 = 次のフレームで、すぐ1回目を撃つ
		}

		break;
	case Phase::Shoot:
		AimAndShowLines(boss, playerPosition);
		// ② 発射: 時間が来るたびに1回撃つ。決めた回数を撃ったら、隙に進む
		if (timer_ <= 0.0f) {
			FireVolley(boss);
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

void BossStateSplash::AimAndShowLines(Boss& boss,const Vector3& playerPosition) {
	if (timer_ > BossConfig::Splash::kAimLockTime) {
		boss.FaceToward(playerPosition);
	}

	const float length =
		BossConfig::Splash::kShotSpeed * BossConfig::Splash::kShotLifeTime;
	const float width = BossConfig::Splash::kShotRadius * 2.0f;
	const Vector3 mouth = GetMouthPosition(boss);
	for (int i = 0; i < BossConfig::Splash::kShotCount; ++i) {
		boss.ShowWarningLine(mouth, GetShowDirection(boss, i), length, width);
	}

}

void BossStateSplash::FireVolley(Boss& boss) {
	// ここでは向きを変えない。線の表示と同じ計算(GetMouthPosition / GetShowDirection)で撃つので、線と弾が必ずそろう
	const Vector3 mouth = GetMouthPosition(boss);
	for (int i = 0; i < BossConfig::Splash::kShotCount; ++i) {
		boss.RequestShot(mouth, GetShowDirection(boss, i));
	}
	// 1回撃つ(全部の弾を同時に出す)ごとに、音は1回
	GameSound::PlaySE(SoundId::SeBossBullet);
}
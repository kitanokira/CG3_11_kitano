#include "BossStateCharge.h"
#include "BossStateChase.h"
#include "../Boss.h"
#include "../BossConfig.h"
#include "../../Util/GameUtil.h"
#include "../../Util/GameSound.h"

namespace {
	void ShowDashPath(Boss& boss) {
		//長さ=突進で進む距離+体の半径
		const float length = BossConfig::Charge::kSpeed * BossConfig::Charge::kDashTime 
			+ BossConfig::kRadius;
		//幅
		const float width = BossConfig::kRadius * 2.0f;
		boss.ShowWarningLine(boss.GetPosition(),
			boss.GetForward(),length,width);

	}
}

void BossStateCharge::Enter(Boss& boss,const Vector3& playerPosition) {
	//構えから始める
	StartPhase(Phase::Windup, BossConfig::Charge::kWindupTime);

	//突進の向きはここで制定
	boss.FaceToward(playerPosition);

	//赤くなり攻撃が来ることを知らせる
	boss.SetColor(BossConfig::kWarningColor);

	// 構えの音(音は約1秒、構えは kWindupTime 秒。余った分は、突進の始まりに少し重なる)
	GameSound::PlaySE(SoundId::SeBossCharge);
}

void BossStateCharge::Update(Boss& boss,float deltaTime, [[maybe_unused]] const Vector3& playerPosition) {

	//時間経過
	GameUtil::CountDown(timer_,deltaTime);
	switch (phase_) {
	case Phase::Windup:
		ShowDashPath(boss);
		// ① 構え: 動かずに待つ(向きと色は、Enter で決めてある)
		if (timer_ <= 0.0f) {
			StartPhase(Phase::Dash, BossConfig::Charge::kDashTime);
			// 突進の音(音は約2秒、突進は kDashTime 秒。余った分は、隙の間も鳴る)
			GameSound::PlaySE(SoundId::SeBossRush);
		}
		break;
	case Phase::Dash:
		// ② 突進: 向いている方向へ、まっすぐ進む
		boss.MoveForward(BossConfig::Charge::kSpeed, deltaTime);
		if (timer_ <= 0.0f) {
			boss.SetColor(BossConfig::kBodyColor); // 攻撃が終わったので、元の色に戻す
			StartPhase(Phase::Recover, BossConfig::Charge::kRecoverTime);
		}
		break;
	case Phase::Recover:
		// ③ 隙: 止まって待つ。終わったら、追いかけるに戻る(突進の状態は、ここで終わり)
		if (timer_ <= 0.0f) {
			boss.ChangeState(std::make_unique<BossStateChase>(BossStateChase::Attack::Splash));
		}
		break;
	default:
		break;
	}
}

const char* BossStateCharge::GetName() const {
	switch (phase_) {
	case Phase::Windup:  return "Charge: Windup";
	case Phase::Dash:    return "Charge: Dash";
	case Phase::Recover: return "Charge: Recover";
	}
	return "Charge"; // ここには来ない(switch で全部の段階を返している)
}

void BossStateCharge::StartPhase(Phase phase, float time) {
	phase_ = phase;
	timer_ = time;
}
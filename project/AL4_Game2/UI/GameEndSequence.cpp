#include "GameEndSequence.h"
#include "../GameConfig.h"
#include <algorithm>

namespace {
	// 揺れのずれを作る
	// - x・y・z を、それぞれ -強さ ～ +強さ の間でランダムに決める
	// - 例: 強さ 0.6 → (0.31, -0.52, 0.08) のようなずれ。毎フレーム変わるので、ガタガタ揺れて見える
	Vector3 MakeShakeOffset(float strength) {
		return Random::RangeVector3({ -strength, -strength, -strength }, { strength, strength, strength });
	}

	// 進み具合 = 経った時間 ÷ かける時間(1 で止める)
	// - 例: 1.5 秒のうち 0.6 秒経った → 0.6 ÷ 1.5 = 0.4
	float GetProgress(float timer, float duration) {
		return (std::min)(timer / duration, 1.0f);
	}
}

void GameEndSequence::Initialize() {
	fade_.Initialize();
}

void GameEndSequence::Start(GameResult result, const Vector3& cameraFrom, const Vector3& cameraTo) {
	cameraFrom_ = cameraFrom;
	cameraTo_ = cameraTo;
	totalTimer_ = 0.0f;

	// 最初の段階は、勝ち負けで変わる
	ChangeStage(result == GameResult::Clear ? Stage::ClearShake : Stage::GameOverSlow);
}

void GameEndSequence::Update(float deltaTime) {
	// 毎フレーム、いったん「爆発しない・揺れない」に戻す(必要な段階だけが、下で決め直す)
	isExplodeTiming_ = false;
	shakeOffset_ = { 0.0f, 0.0f, 0.0f };

	// 演出していないとき・終わったあとは、何もしない(終わったあとは、黒いまま切り替えを待つ)
	if (!IsPlaying() || IsFinished()) {
		return;
	}

	stageTimer_ += deltaTime;
	totalTimer_ += deltaTime;
	fade_.Update(deltaTime);

	switch (stage_) {
	case Stage::ClearShake: {
		// 揺れの強さ = いちばん強い揺れ × 進み具合(だんだん強くなる)
		// - 例: 1.5 秒のうち 0.75 秒経った → 0.6 × 0.5 = 0.3
		const float progress = GetProgress(stageTimer_, EndingConfig::kClearShakeTime);
		shakeOffset_ = MakeShakeOffset(EndingConfig::kShakeStrength * progress);

		// 時間になったら、爆発して、次へ
		if (stageTimer_ >= EndingConfig::kClearShakeTime) {
			isExplodeTiming_ = true;
			ChangeStage(Stage::ClearAfterglow);
		}
		break;
	}
	case Stage::ClearAfterglow: {
		//揺れの強さ＝爆発の揺 x 残りの割合
		//- 残りの割合 = 1 - 進み具合
		const float remain = 1.0f - GetProgress(stageTimer_,EndingConfig::kAfterExplosionTime);
		shakeOffset_ = MakeShakeOffset(EndingConfig::kExplosionShakeStrength * remain);
	
		if (stageTimer_ >= EndingConfig::kAfterExplosionTime) {
			ChangeStage(Stage::FadeOut);
		}

		break;
	}
	case Stage::GameOverSlow:
		if (stageTimer_ >= EndingConfig::kGameOverSlowTime) {
			ChangeStage(Stage::FadeOut);
		}
		break;
	case Stage::FadeOut:
		// 暗くなりきったら、終わり
		if (fade_.IsFinished()) {
			ChangeStage(Stage::Finished);
		}
		break;
	default:
		break;
	}
}

void GameEndSequence::Draw() {
	fade_.Draw();
}

float GameEndSequence::GetTimeScale() const {
	//スローにするのは、爆発の前と負けたときだけ、
	//爆発の後はいつもの速さに戻す
	if (stage_ ==Stage::ClearShake || stage_ == Stage::GameOverSlow) {
		return EndingConfig::kSlowTimeScale;
	}
	return 1.0f;
}

float GameEndSequence::GetZoomRate() const {
	// 距離の倍率 = 1 から、寄りきったときの倍率へ、進み具合の分だけ近づける
	// - 1 + (寄りきった倍率 - 1) × 進み具合
	// - 例: 進み具合 0.75 → 1 + (0.5 - 1) × 0.75 = 0.625(いつもの 62.5% の距離)
	return 1.0f + (EndingConfig::kZoomRate - 1.0f) * GetZoomProgress();
}

Vector3 GameEndSequence::GetCameraTarget() const {
	// 見る点 = 見ていた点 + (寄せる先 - 見ていた点) × 進み具合
	// - 進み具合 0 → 見ていた点、1 → 寄せる先、0.5 → ちょうど真ん中
	return cameraFrom_ + (cameraTo_ - cameraFrom_) * GetZoomProgress();
}

void GameEndSequence::ChangeStage(Stage next) {
	stage_ = next;
	stageTimer_ = 0.0f;

	if (next == Stage::FadeOut) {
		fade_.StartFadeOut(EndingConfig::kFadeTime);
	}
}

float GameEndSequence::GetZoomProgress() const {
	if (!IsPlaying()) {
		return 0.0f;
	}

	// 時間の進み具合を、「最初は速く、最後はゆっくり」に変える
	// - 1 - (1 - t)²。t は時間の進み具合(0 ～ 1)
	// - 例: t = 0.5 → 1 - 0.5² = 0.75(時間は半分でも、寄りは 4分の3 まで進んでいる)
	// - 寄りきる直前にゆっくりになるので、ピタッと止まらず、なめらかに見える
	const float t = GetProgress(totalTimer_, EndingConfig::kZoomTime);
	return 1.0f - (1.0f - t) * (1.0f - t);
}
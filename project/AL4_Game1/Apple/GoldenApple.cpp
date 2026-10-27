#include"GoldenApple.h"
#include"../Effect/GameEffect.h"

GoldenApple::GoldenApple(ObjModel* model, const Vector3& startPosition) : BaseApple(model, startPosition) {
	fallSpeedScale_ = AppleConfig::kGoldSpeedScale;                        // 速く落ちる
}

void GoldenApple::OnCaught(GameStats& stats) {
	stats.score += static_cast<int>(AppleConfig::kNormalScore * stats.GetComboMultiplier());
	stats.AddCombo();
	++stats.caughtCount;
	stats.feverRequested = true;   // フィーバーを始める(GameScene が受け取る)
}

void GoldenApple::OnLanded(GameStats& stats) {
	if (stats.isFever) {
		stats.ResetCombo();
		return;
	}
	stats.ResetCombo();   // 落とすと、コンボが切れる
}

void GoldenApple::Update(float deltaTime) {
	BaseApple::Update(deltaTime);   // これまでの動き(大きくなる、揺れる、落ちる)は、そのまま

	// 一定の間隔ごとに、自分の位置にキラキラを出す
	if(phase_==Phase::kFall||phase_ == Phase::kBounce)
	sparkleTimer_ += deltaTime;
	if (sparkleTimer_ >= kSparkleInterval) {
		sparkleTimer_ -= kSparkleInterval;
		GameEffects::SpawnGoldTrail(GetSphere().center);
	}
}
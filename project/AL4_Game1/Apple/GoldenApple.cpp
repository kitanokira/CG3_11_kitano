#include"GoldenApple.h"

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
	stats.ResetCombo();   // 落とすと、コンボが切れる
}
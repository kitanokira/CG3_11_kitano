#include"GoldenApple.h"

GoldenApple::GoldenApple(ObjModel* model, const Vector3& startPosition) : BaseApple(model, startPosition) {
	object_->CreateOwnMaterial().SetColor({ 1.0f, 0.85f, 0.1f, 1.0f });   // 金色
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
#include "NormalApple.h"

NormalApple::NormalApple(ObjModel* model, const Vector3& startPosition) : BaseApple(model, startPosition) {
	
}

void NormalApple::OnCaught(GameStats& stats) {
	// コンボを足す前の倍率で計算する(10コンボ目を取った瞬間は、まだ ×1.0)
	stats.score += static_cast<int>(AppleConfig::kNormalScore * stats.GetComboMultiplier());
	stats.AddCombo();
	++stats.caughtCount;
}

void NormalApple::OnLanded(GameStats& stats) {
	if (stats.isFever) {
		return;
	}
	stats.ResetCombo(); // 通常リンゴは、地面に落とすとコンボが切れる(仕様書)
}

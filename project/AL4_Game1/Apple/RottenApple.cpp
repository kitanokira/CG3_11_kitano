#include"RottenApple.h"
#include"../Color.h"

RottenApple::RottenApple(ObjModel* model, const Vector3& startPosition) : BaseApple(model, startPosition) {
	object_->CreateOwnMaterial().SetColor({ ColorToVector4(0x674e04FF) });   // 茶色
}

void RottenApple::OnCaught(GameStats& stats) {
	stats.ResetCombo();   // ペナルティ。スコアは入らない、取った数にも数えない
	stats.stunRequested = true;
}

void RottenApple::OnLanded(GameStats&) {
	// 何もしない(腐ったリンゴが落ちても、コンボは切れない)
}
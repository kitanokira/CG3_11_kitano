#pragma once
#include "Projectile.h"

// 針。プレイヤーが撃つ、泡を割るための弾。撃つとクールタイムに入る(クールタイムは Player が管理する)。
// 泡に当たると、泡を破裂させる。敵に当たっても、ダメージは与えない(すり抜ける)。
// (当たったときの処理は、GamePlayScene::CheckCollisions にある)
class NeedleProjectile : public Projectile {
public:
	/// <param name="model">見た目に使うモデル(持ち主ではない)。針のモデルができるまでは、泡の球を細長くして代用する</param>
	explicit NeedleProjectile(ObjModel* model);
};

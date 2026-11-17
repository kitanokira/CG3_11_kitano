#pragma once
#include "Projectile.h"

// 泡弾。プレイヤーが撃つ、小さな泡。何発でも撃てる。
// 通常敵(魚)に当たると、敵を泡に閉じ込める。泡弾そのものに、敵を倒す力はない。
// (当たったときの処理は、GamePlayScene::CheckCollisions にある)
class BubbleProjectile : public Projectile {
public:
	/// <param name="model">泡のモデル(持ち主ではない)</param>
	explicit BubbleProjectile(ObjModel* model);
};

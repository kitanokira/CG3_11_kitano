#include "BubbleProjectile.h"
#include "../GameConfig.h"

BubbleProjectile::BubbleProjectile(ObjModel* model)
	: Projectile(model, { BubbleShotConfig::kSpeed, BubbleShotConfig::kLifeTime, BubbleShotConfig::kRadius }) {
	// 泡のモデルは半径1なので、拡大率 = 半径になる
	const float radius = BubbleShotConfig::kRadius;
	object_.transform.scale_ = { radius, radius, radius };
}

#include "WaterProjectile.h"
#include "../Enemy/BossConfig.h"

WaterProjectile::WaterProjectile(ObjModel* model)
	: Projectile(model, { BossConfig::Splash::kShotSpeed, BossConfig::Splash::kShotLifeTime, BossConfig::Splash::kShotRadius }) {
	// 泡のモデルは半径1なので、拡大率 = 半径になる
	const float radius = BossConfig::Splash::kShotRadius;
	object_.transform.scale_ = { radius, radius, radius };

	// 泡のモデルは半透明なので、この弾だけの Material を作って、不透明の水色にする(泡弾と見分けるため)
	Material& material = object_.CreateOwnMaterial();
	material.SetColor(BossConfig::Splash::kShotColor);
}
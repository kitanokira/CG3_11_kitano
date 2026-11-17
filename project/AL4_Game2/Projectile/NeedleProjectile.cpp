#include "NeedleProjectile.h"
#include "../GameConfig.h"

NeedleProjectile::NeedleProjectile(ObjModel* model)
	: Projectile(model, { NeedleConfig::kSpeed, NeedleConfig::kLifeTime, NeedleConfig::kRadius }) {
	// 球を、前後(Z)に長く、上下左右に細くして、針の形にする
	object_.transform.scale_ = { NeedleConfig::kThickness, NeedleConfig::kThickness, NeedleConfig::kLength };

	// 泡のモデルは半透明の水色なので、この針だけの Material を作って、不透明の銀色にする
	Material& material = object_.CreateOwnMaterial();
	material.SetColor({ 0.9f, 0.9f, 0.95f, 1.0f });
}

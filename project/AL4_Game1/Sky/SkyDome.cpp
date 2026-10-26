#include "SkyDome.h"
#include "../Asset/GameResources.h"

void SkyDome::Initialize(float rotateSpeed) {
	rotateSpeed_ = rotateSpeed;

	object_ = std::make_unique<Object3D>(GameResources::GetModel(ModelID::Sky));

	// このオブジェクト専用の、マテリアルを作る
	//   ・ライトなし(LightingMode::None): 絵の色が、そのまま出る(影や明るさの変化が付かない)
	//   ・ハイライトの色を黒にする: 球の表面に、光の反射(テカリ)が出ないようにする
	Material& material = object_->CreateOwnMaterial();
	material.SetLightingMode(LightingMode::None);
	material.SetSpecularColor({ 0.0f, 0.0f, 0.0f });
}

void SkyDome::Update(float deltaTime, const Vector3& cameraPosition) {
	auto& transform = object_->transform;

	// 中心を、カメラの位置に合わせる(カメラが、いつも、球の中心にいる)
	transform.translation_ = cameraPosition;

	// y 軸の周りに、ゆっくり回す(回る速さ × 経過時間 だけ、角度を増やす)
	transform.rotation_.y += rotateSpeed_ * deltaTime;
}

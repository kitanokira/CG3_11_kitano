#include "Camera.h"
#include "Graphics/DirectXCommon.h"
#include "Camera/CameraManager.h"
#include "Graphics/RenderTexture/RenderTexture.h"

Camera::Camera() {
    // 画面サイズからアスペクト比を決める(Engine::Initializeより後に作ること)
    aspectRatio_ = float(DirectXCommon::GetInstance()->GetWidth()) / float(DirectXCommon::GetInstance()->GetHeight());
}

Camera::~Camera() {
    CameraManager::Unregister(this);
}

void Camera::Initialize() {
    CreateConstBuffer();
    Map();
}

void Camera::CreateConstBuffer() {
    constBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ConstBufferDataCamera));

	constBufferForPS_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ConstBufferDataCameraForPS));

}

void Camera::Map() {
    constBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&constMap_));

	constBufferForPS_->Map(0, nullptr, reinterpret_cast<void**>(&constMapForPS_));
}


void Camera::SetTargetTexture(RenderTexture* target) {
	targetTexture_ = target;
	if (target != nullptr) {
		aspectRatio_ = target->GetAspectRatio();   // 画像の縦横比に合わせる(合わせないと、絵が伸び縮みする)
	}
}

void Camera::UpdateMatrix() {
	SetWorldMatrix(MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate));
}

void Camera::SetWorldMatrix(const Matrix4x4& worldMatrix) {
	matWorld_ = worldMatrix;
	matView = Inverse(matWorld_);
	matProjection = MakePerspectiveFovMatrix(fovY_, aspectRatio_, nearZ_, farZ_);
	matViewProjection_ = Multiply(matView, matProjection);
}

void Camera::TransferMatrix() {
	constMap_->view = matView;
	constMap_->projection = matProjection;

	constMapForPS_->worldPosition = transform_.translate;
}

void Camera::Update() {
	UpdateMatrix();
	TransferMatrix();
}
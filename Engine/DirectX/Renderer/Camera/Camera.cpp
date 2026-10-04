#include "Camera.h"
#include "../DirectXCommon.h"
#include "../../../WIndow/WinApp.h"

Camera::Camera() {
    // 画面サイズからアスペクト比を決める
    aspectRatio_ = float(WinApp::GetInstance()->GetClientWidth()) / float(WinApp::GetInstance()->GetClientHeight());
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


void Camera::UpdateMatrix() {
	Matrix4x4 matWorld = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	matView = Inverse(matWorld);
	matProjection = MakePerspectiveFovMatrix(fovY_, aspectRatio_, nearZ_, farZ_);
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
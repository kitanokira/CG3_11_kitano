#include "Camera.h"
#include "../DirectXCommon.h"


void Camera::Initialize() {
    CreateConstBuffer();
    Map();
}

void Camera::CreateConstBuffer() {
    constBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ConstBufferDataCamera));

}

void Camera::Map() {
    constBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&constMap_));
}


void Camera::Update() {
    // transform_からワールド行列を作り、その逆行列がView行列
    Matrix4x4 matWorld = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    matView = Inverse(matWorld);

    matProjection = MakePerspectiveFovMatrix(fovY_, aspectRatio_, nearZ_, farZ_);

    // CBに書き込み(GPUへ転送)
    constMap_->view = matView;
    constMap_->projection = matProjection;
}
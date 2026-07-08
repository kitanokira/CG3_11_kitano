#include "Camera.h"

void Camera::Update() {
    Matrix4x4 cameraMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    matView = Inverse(cameraMatrix);
    matProjection = MakePerspectiveFovMatrix(fovY_, aspectRatio_, nearZ_, farZ_);
}
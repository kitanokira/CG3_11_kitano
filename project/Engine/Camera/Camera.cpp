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
	if (useObliquePlane_) {
		ApplyObliqueClip();   // 合成行列を作る前に書き換える(合成行列にも反映するため)
	}
	matViewProjection_ = Multiply(matView, matProjection);
}

void Camera::SetObliqueClipPlane(const Vector4& worldPlane) {
	obliquePlane_ = worldPlane;
	useObliquePlane_ = true;
}

void Camera::ClearObliqueClipPlane() {
	useObliquePlane_ = false;
}

void Camera::ApplyObliqueClip() {
	// Eric Lengyel の方法(Oblique View Frustum Depth Projection and Clipping)を、
	// 行ベクトル・左手系・z が 0〜1 の、MakePerspectiveFovMatrix の形(m[2][3] = 1、m[3][3] = 0)に合わせたもの

	// ① ワールドの平面を、カメラから見た座標(ビュー空間)の平面 c に直す
	//    (ワールド行列 matWorld_ は、ビュー空間 → ワールドの変換。その各行と、平面の内積を取る)
	const float plane[4] = { obliquePlane_.x, obliquePlane_.y, obliquePlane_.z, obliquePlane_.w };
	float c[4];
	for (int j = 0; j < 4; ++j) {
		c[j] = 0.0f;
		for (int i = 0; i < 4; ++i) {
			c[j] += matWorld_.m[j][i] * plane[i];
		}
	}

	// ② 画面の角のうち、平面の反対側にある角(ビュー空間)を求める。元の射影行列で計算する
	//    (0 は、+1 と数える)
	const float sx = (c[0] >= 0.0f) ? 1.0f : -1.0f;
	const float sy = (c[1] >= 0.0f) ? 1.0f : -1.0f;
	const float q[4] = {
		sx / matProjection.m[0][0],
		sy / matProjection.m[1][1],
		1.0f,
		(1.0f - matProjection.m[2][2]) / matProjection.m[3][2],
	};

	// ③ z の列だけを、平面に合わせた値に入れ替える。x, y, w の列は変えないので、物の画面上の位置・大きさは変わらない
	const float dot = c[0] * q[0] + c[1] * q[1] + c[2] * q[2] + c[3] * q[3];
	const float scale = 1.0f / dot;
	matProjection.m[0][2] = scale * c[0];
	matProjection.m[1][2] = scale * c[1];
	matProjection.m[2][2] = scale * c[2];
	matProjection.m[3][2] = scale * c[3];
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
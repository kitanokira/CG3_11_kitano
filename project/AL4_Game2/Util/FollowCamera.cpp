#include"FollowCamera.h"
#include"GameUtil.h"
#include"../GameConfig.h"
#include<Engine.h>
#include<algorithm>
#include<cmath>

void FollowCamera::Initialize(Camera* camera,const Vector3& targetPosition,float targetYaw) {
	camera_ = camera;
	yaw_ = targetYaw;
	ApplyToCamera(targetPosition);
}

void FollowCamera::Update(float deltaTime,const Vector3& targetPosition,float targetYaw) {
	// 船の向きとの差を、-π ～ +π に折り返す
	//    (折り返さないと、差が 350度 のとき、近い -10度 ではなく、逆回りに一周してしまう)
	const float diff = GameUtil::WrapAngle(targetYaw - yaw_);

	//差の一部だけ近づく
	const float t = (std::min)(CameraConfig::kFollowResponse * deltaTime, 1.0f);
	yaw_ += diff * t;

	ApplyToCamera(targetPosition);

}

void FollowCamera::ApplyToCamera(const Vector3& targetPosition) {
	//位置: 船から、カメラの向きの反対(後ろ)へ kBack、上へ kHeight
	const Vector3 forward = GameUtil::YawToDirection(yaw_);
	camera_->transform_.translate={
		targetPosition.x - forward.x * CameraConfig::kBack,
		targetPosition.y + CameraConfig::kHeight,
		targetPosition.z - forward.z * CameraConfig::kBack,
	};

	// 回転: X = 見下ろす角度(高さと後ろへの距離から求める)、Y = カメラの向き
	//    エンジンは X → Y の順に回すので、「斜めに見下ろしたまま、向きだけ回る」になる
	camera_->transform_.rotate={std::atan2(CameraConfig::kHeight, CameraConfig::kBack),yaw_,0.0f};

	camera_->Update();
}
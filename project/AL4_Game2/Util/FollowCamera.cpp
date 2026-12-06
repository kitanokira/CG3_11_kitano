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

// 寄りと揺れを覚えておく(次の Update の ApplyToCamera で使う)
void FollowCamera::SetEffect(float zoomRate, const Vector3& shakeOffset) {
	zoomRate_ = zoomRate;
	shakeOffset_ = shakeOffset;
}

void FollowCamera::ApplyToCamera(const Vector3& targetPosition) {
	// 船からの距離に、寄りの倍率を掛ける
	// - 例: 後ろへ 22・上へ 40、倍率 0.5 → 後ろへ 11・上へ 20
	const float back = CameraConfig::kBack * zoomRate_;
	const float height = CameraConfig::kHeight * zoomRate_;

	//位置: 船から、カメラの向きの反対(後ろ)へ back、上へ height。最後に揺れのずれを足す
	const Vector3 forward = GameUtil::YawToDirection(yaw_);
	camera_->transform_.translate={
		targetPosition.x - forward.x * back + shakeOffset_.x,
		targetPosition.y + height + shakeOffset_.y,
		targetPosition.z - forward.z * back + shakeOffset_.z,
	};

	// 回転: X = 見下ろす角度(高さと後ろへの距離から求める)、Y = カメラの向き
	//    エンジンは X → Y の順に回すので、「斜めに見下ろしたまま、向きだけ回る」になる
	//    高さと距離に同じ倍率を掛けても、比は変わらないので、寄っても見下ろす角度は同じ
	//    (例: atan2(40, 22) と atan2(20, 11) は同じ角度)
	camera_->transform_.rotate={std::atan2(CameraConfig::kHeight, CameraConfig::kBack),yaw_,0.0f};

	camera_->Update();
}
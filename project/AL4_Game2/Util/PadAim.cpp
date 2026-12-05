#include"PadAim.h"
#include"GameUtil.h"
#include<Engine.h>

bool PadAim::GetDirection(float cameraYaw,Vector3& outDirection) {
	//スティックの値(-1~+1)。上が＋Y
	const float stickX = Input::GetRightStickX();
	const float stickY = Input::GetRightStickY();
	if (stickX == 0.0f && stickY == 0.0f) {
		return false;//倒してない
	}

	//カメラの前と右
	const Vector3 forward = GameUtil::YawToDirection(cameraYaw);
	const Vector3 right = { forward.z,0.0f,-forward.x };//前を右へ90°回転させたもの

	//  右 × 横 + 前 × 縦。長さは、倒し具合で変わるので、1にそろえる
	outDirection = Normalize(right * stickX + forward * stickY);
	return true;
}
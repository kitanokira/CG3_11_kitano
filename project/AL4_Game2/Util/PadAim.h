#pragma once
#include "Math/Vector.h"

// 右スティックで狙う向きを求める。
// スティックの上 = 画面の上(カメラの前)、右 = 画面の右。
namespace PadAim {

	/// <summary>
	/// 右スティックの倒した向きを、世界(XZ平面)の向きに直す
	/// </summary>
	/// <param name="cameraYaw">カメラが向いている角度(FollowCamera::GetYaw)</param>
	/// <param name="outDirection">求めた向き(長さ1。false のときは、書き換えない)</param>
	/// <returns>スティックを倒していれば true</returns>
	bool GetDirection(float cameraYaw, Vector3& outDirection);

} // namespace PadAim
#pragma once
#include "Math/Vector.h"

class Camera;

// マウスで狙う点を求める。
// エンジンの Input は、マウスの「動いた量」しか持っていないので、カーソルの位置は、Windowsから直接もらう。
namespace MouseAim {

	/// <summary>
	/// マウスカーソルが指している、水平な面(高さ planeY)の上の、ワールド座標を求める
	/// </summary>
	/// <param name="camera">画面を映しているカメラ(Update 済みであること)</param>
	/// <param name="planeY">面の高さ(水面なら 0)</param>
	/// <param name="outPoint">求めた点(false のときは、書き換えない)</param>
	/// <returns>求められたら true(カメラが面と平行・面がカメラの後ろ、などのときは false)</returns>
	bool GetPointOnPlane(const Camera& camera, float planeY, Vector3& outPoint);

} // namespace MouseAim

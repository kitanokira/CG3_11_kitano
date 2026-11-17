#include "MouseAim.h"
#include "Base/WinApp.h"
#include "Camera/Camera.h"
#include <cmath>

bool MouseAim::GetPointOnPlane(const Camera& camera, float planeY, Vector3& outPoint) {
	// ① マウスカーソルの位置を、ウィンドウの中の座標(左上が原点。単位はピクセル)でもらう
	const HWND hwnd = WinApp::GetInstance()->GetHwnd();
	POINT cursor{};
	RECT client{};
	if (!GetCursorPos(&cursor) || !ScreenToClient(hwnd, &cursor) || !GetClientRect(hwnd, &client)) {
		return false;
	}
	const float width = static_cast<float>(client.right - client.left);
	const float height = static_cast<float>(client.bottom - client.top);
	if (width <= 0.0f || height <= 0.0f) {
		return false; // 最小化しているときなど
	}

	// ② ピクセルの座標を、-1 〜 +1 の座標(正規化デバイス座標)に直す
	//    画面の y は下向きがプラス、こちらは上向きがプラスなので、y は反転する
	const float ndcX = static_cast<float>(cursor.x) / width * 2.0f - 1.0f;
	const float ndcY = 1.0f - static_cast<float>(cursor.y) / height * 2.0f;

	// ③ 「ビュー × 射影」の逆行列で、画面上の点を、ワールドの点に戻す
	//    奥行き 0(一番手前)と 1(一番奥)の2点を戻すと、カーソルから奥へのびる線(レイ)になる
	const Matrix4x4 inverseViewProjection = Inverse(camera.GetViewProjectionMatrix());
	const Vector3 nearPoint = VectorTransform({ ndcX, ndcY, 0.0f }, inverseViewProjection);
	const Vector3 farPoint = VectorTransform({ ndcX, ndcY, 1.0f }, inverseViewProjection);
	const Vector3 ray = farPoint - nearPoint;

	// ④ レイが、高さ planeY の水平な面と交わる点を求める
	//    nearPoint + ray × t の高さが planeY になる t を解く
	if (std::abs(ray.y) < 0.0001f) {
		return false; // レイが面と平行(交わらない)
	}
	const float t = (planeY - nearPoint.y) / ray.y;
	if (t < 0.0f) {
		return false; // 面が、カメラの後ろ側にある
	}

	outPoint = nearPoint + ray * t;
	return true;
}

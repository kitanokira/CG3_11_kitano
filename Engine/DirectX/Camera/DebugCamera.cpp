#include "DebugCamera.h"
#include "../InputManager/InputManager.h"

namespace {
	constexpr float kWheelSensitivity = 0.001f; // 前後の速さ係数
	constexpr float kMoveSensitivity = 0.01f;//左右上下移動の速さ係数
	constexpr float kRotateSensitivity = 0.001f;// 回転の速さ係数
	constexpr int32_t kMouseButtonRight = 1;  // DirectInput準拠: 0=左, 1=右, 2=中
	constexpr int32_t kMouseButtonMiddle = 2;
}

void DebugCamera::Update() {

	// ─── 1. 前後移動(マウスホイール) ───
	int32_t wheel = Input::GetWheel();
	if (wheel != 0) {
		float speed = static_cast<float>(wheel) * kWheelSensitivity; // ホイールの単位に合わせて調整
		// カメラ移動ベクトル(ローカルのZ方向)
		Vector3 move = { 0.0f, 0.0f, speed };

		// 移動ベクトルを角度分だけ回転させる(平行移動なしの回転行列)
		Matrix4x4 rotateMatrix = MakeAffineMatrix({ 1,1,1 }, camera_.transform_.rotate, { 0,0,0 });
		move = VectorTransform(move, rotateMatrix);

		// 移動ベクトル分だけ座標を加算する
		camera_.transform_.translate = camera_.transform_.translate + move;
	}
	// ─── 2. 左右・上下移動(中ボタンドラッグ) ───
	if (Input::IsPressMouse(kMouseButtonMiddle)) {
		MouseMove mouseMove = Input::GetMouseMove();

		float speedX = static_cast<float>(mouseMove.x) * kMoveSensitivity;
		float speedY = static_cast<float>(-mouseMove.y) * kMoveSensitivity; // 上方向がプラスになるよう反転

		// カメラ移動ベクトル(ローカルのX・Y方向)
		Vector3 move = { speedX, speedY, 0.0f };

		// 移動ベクトルを角度分だけ回転させる
		Matrix4x4 rotateMatrix = MakeAffineMatrix({ 1,1,1 }, camera_.transform_.rotate, { 0,0,0 });
		move = VectorTransform(move, rotateMatrix);

		// 移動ベクトル分だけ座標を加算する
		camera_.transform_.translate = camera_.transform_.translate + move;
	}

	// ─── 3. 回転(右ドラッグ) ───
	if (Input::IsPressMouse(kMouseButtonRight)) {
		MouseMove mouseMove = Input::GetMouseMove();

		// X軸周り回転(縦方向のドラッグ)
		camera_.transform_.rotate.x += static_cast<float>(mouseMove.y) * kRotateSensitivity;
		// Y軸周り回転(横方向のドラッグ)
		camera_.transform_.rotate.y += static_cast<float>(mouseMove.x) * kRotateSensitivity;
		// Z軸周り回転は今回未使用(必要ならホイールクリック+横ドラッグ等を後で割り当て)
	}

	// ─── ビュー・射影行列の更新 ───
	camera_.Update();
}
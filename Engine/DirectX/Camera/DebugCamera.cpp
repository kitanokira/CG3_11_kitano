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
		move = VectorTransform(move, matRot_);

		// 移動ベクトル分だけ座標を加算する
		translation_ += move;
	}

	// ─── 2. 左右・上下移動(中ボタンドラッグ) ───
	if (Input::IsPressMouse(kMouseButtonMiddle)) {
		MouseMove mouseMove = Input::GetMouseMove();

		float speedX = static_cast<float>(-mouseMove.x) * kMoveSensitivity;
		float speedY = static_cast<float>(mouseMove.y) * kMoveSensitivity; // 上方向がプラスになるよう反転

		// カメラ移動ベクトル(ローカルのX・Y方向)
		Vector3 move = { speedX, speedY, 0.0f };

		// 移動ベクトルを角度分だけ回転させる
		move = VectorTransform(move, matRot_);

		// 移動ベクトル分だけ座標を加算する
		translation_ += move;
	}

	// ─── 3. 回転(右ドラッグ) ───
	if (Input::IsPressMouse(kMouseButtonRight)) {
		MouseMove mouseMove = Input::GetMouseMove();

		Matrix4x4 matRotDelta = MakeIdentity4x4();
		matRotDelta = Multiply(matRotDelta, MakeRotateXMatrix(static_cast<float>(mouseMove.y) * kRotateSensitivity));
		matRotDelta = Multiply(matRotDelta, MakeRotateYMatrix(static_cast<float>(mouseMove.x) * kRotateSensitivity));

		matRot_ = Multiply(matRotDelta, matRot_);
	}

	// ─── 4. camera_の行列を更新 ───
	Matrix4x4 translateMatrix = MakeTranslateMatrix(translation_);
	Matrix4x4 worldMatrix = Multiply(matRot_, translateMatrix);
	camera_.matView = Inverse(worldMatrix);

	camera_.matProjection = MakePerspectiveFovMatrix(
		camera_.fovY_, camera_.aspectRatio_, camera_.nearZ_, camera_.farZ_);
}
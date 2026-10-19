#include "DebugCamera.h"
#include "Input/InputManager.h"

namespace {
	constexpr float kWheelSensitivity = 0.005f; // 前後の速さ係数
	constexpr float kMoveSensitivity = 0.01f;//左右上下移動の速さ係数
	constexpr float kRotateSensitivity = 0.001f;// 回転の速さ係数
	constexpr int32_t kMouseButtonRight = 1;  // DirectInput準拠: 0=左, 1=右, 2=中
	constexpr int32_t kMouseButtonMiddle = 2;
}

void DebugCamera::Initialize() {
	camera_.Initialize();
}

void DebugCamera::Update() {

	// ─── 1. 前後移動(マウスホイール) ───
	int32_t wheel = Input::GetWheel();
	if (wheel != 0) {
		distance_ -= static_cast<float>(wheel) * kWheelSensitivity; // ホイールの単位に合わせて調整
		if (distance_ < 5.0f) distance_ = 5.0f; // 近づきすぎ防止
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
		pivot_ += move;
	}

	// ─── 3. 回転(右ドラッグ) ───
	if (Input::IsPressMouse(kMouseButtonRight)) {
		MouseMove mouseMove = Input::GetMouseMove();

		Matrix4x4 matRotDelta = MakeIdentity4x4();
		matRotDelta = Multiply(matRotDelta, MakeRotateXMatrix(static_cast<float>(mouseMove.y) * kRotateSensitivity));
		matRotDelta = Multiply(matRotDelta, MakeRotateYMatrix(static_cast<float>(mouseMove.x) * kRotateSensitivity));

		matRot_ = Multiply(matRotDelta, matRot_);
	}

	// ─── 4. カメラの位置を計算(ピボットから距離分だけ、現在の向きの逆方向に離れた位置) ───
	Vector3 offset = { 0.0f, 0.0f, -distance_ };
	offset = VectorTransform(offset, matRot_);
	Vector3 cameraPos = pivot_ + offset;

	// ─── 5. ビュー行列の更新 ───
	Matrix4x4 translateMatrix = MakeTranslateMatrix(cameraPos);
	Matrix4x4 worldMatrix = Multiply(matRot_, translateMatrix);
	// ビュー行列・射影行列・合成行列を、Cameraにまとめて計算させる
	camera_.SetWorldMatrix(worldMatrix);

	// ─── 6. ワールド座標もtransform_に反映(Specular計算などで使うため) ───
	camera_.transform_.translate = cameraPos;

	// ─── 7. 自分の定数バッファへ転送(CameraManagerで切り替えて、そのまま描画に使えるように) ───
	camera_.TransferMatrix();
}
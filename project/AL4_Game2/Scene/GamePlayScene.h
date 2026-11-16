#pragma once
#include <Engine.h>

// ゲームプレイシーン。今は、カメラとライトだけの空のシーン。ゲームの中身は、ここに足していく
class GamePlayScene : public BaseScene {
public:
	// 最初に1回だけ: 読み込みと生成
	void Initialize() override;

	// 毎フレーム: 更新
	void Update() override;

	// 毎フレーム: 描画の登録
	void Draw() override;

private:
#ifdef USE_IMGUI
	void DrawImGui();
#endif

	// カメラ(CameraManagerに1台も登録されていないと、描画のassertで止まる)
	Camera camera_;
	DebugCamera debugCamera_;          // Spaceで切り替え(ImGuiありの構成だけ)
	bool isDebugCameraActive_ = false;

	// ライト(平行光源)
	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity_ = 1.0f;
};

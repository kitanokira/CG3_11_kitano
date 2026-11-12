#pragma once
#include <Engine.h>

// 空の土台のシーン。カメラ(main / debug。Spaceで切り替え)と、ImGuiの窓だけを持つ。
// 新しい演出を作るときは、ここから始める。
class DemoScene : public BaseScene {
public:
	// 最初に1回だけ: カメラを作る
	void Initialize() override;

	// 終了処理(今は、特別な後始末はない)
	void Finalize() override;

	// 毎フレーム: 更新
	void Update() override;

	// 毎フレーム: 描画の登録
	void Draw() override;

private:
#ifdef USE_IMGUI
	void DrawImGui();
#endif

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;
};

#pragma once
#include <Engine.h>

// 必須要件のシーン: Instancingを使って、板ポリを10個表示する。
// 粒のグループ(1グループ = 粒の配列バッファ1つ + DrawInstanced 1回)に、10個の粒を置く。
// ImGuiのグループの表示で、Alive が 10 になる。
class InstancingScene : public BaseScene {
public:
	// 最初に1回だけ: 粒のグループとカメラを作り、10個を置く
	void Initialize() override;

	// 終了処理: 作ったグループを片付け、ビルボードの設定を元に戻す
	void Finalize() override;

	// 毎フレーム: 更新
	void Update() override;

	// 毎フレーム: 描画の登録(粒は、エンジンが自動で描くので、今は何もない)
	void Draw() override;

private:
#ifdef USE_IMGUI
	void DrawImGui();
#endif

	// 粒のグループ名(CreateParticleGroup / RemoveParticleGroup / Emitで、同じ名前を使う)
	static constexpr const char* kGroupName = "instancing";

	static constexpr uint32_t kQuadCount = 10;   // 表示する板ポリの数
	static constexpr float kQuadSize = 2.0f;     // 板ポリ1枚の大きさ
	static constexpr Vector3 kQuadStep{ 0.15f, -0.2f, 0.4f };   // 1枚ごとに、右・上・奥へずらす量(等間隔)
	static constexpr Vector3 kQuadStart{ -1.5f, 0.0f, 0.0f };   // いちばん手前の板の位置

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;
};

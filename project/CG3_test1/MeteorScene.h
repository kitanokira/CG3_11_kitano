#pragma once
#include <Engine.h>
#include "MeteoriteManager.h"

// 隕石の演出シーン(第1の状態)。隕石が、決めた角度で斜めに落ちながら軌跡を引き、y = 0 に着くと消える。
// 隕石の出し方は MeteoriteManager、軌跡の見た目はパーティクルグループ "meteorTrail" の設計図で決まる(どちらもImGuiで編集できる)。
class MeteorScene : public BaseScene {
public:
	// 最初に1回だけ: 軌跡のグループ・隕石・カメラを作る
	void Initialize() override;

	// 終了処理: 作ったグループを片付ける
	void Finalize() override;

	// 毎フレーム: 更新
	void Update() override;

	// 毎フレーム: 描画の登録(隕石と粒は、エンジンが自動で描くので、今は何もない)
	void Draw() override;

private:
#ifdef USE_IMGUI
	void DrawImGui();
	void DrawLandingArea();   // 着地する範囲を、デバッグ線の四角で表示する
#endif

	// 軌跡の粒のグループ名(CreateParticleGroup / RemoveParticleGroup / エミッターで、同じ名前を使う)
	static constexpr const char* kTrailGroupName = "meteorTrail";

	MeteoriteManager meteoriteManager_;

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;
	bool showLandingArea_ = true;   // 着地範囲の四角を表示するか(ImGuiで切り替え)
	float farClip_ = 1000.0f;       // カメラが描く、いちばん遠い距離(Cameraの初期値100では、着地範囲を広げると奥が切れる)
};

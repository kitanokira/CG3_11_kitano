#pragma once
#include <Engine.h>
#include "MeteoriteManager.h"

// 隕石の演出シーン。隕石が、決めた角度で斜めに落ちながら軌跡を引き、y = 0 の水面に着くと水しぶきを上げて消える。
// 水面には、空と隕石・粒が映る(平面反射)。隕石は、水の大きさから端の余白を引いた範囲に落ちる。
// 隕石の出し方は MeteoriteManager、粒の見た目はパーティクルグループ(軌跡・水滴・霧。名前は Meteorite::k...GroupName)の設計図で決まる(どちらもImGuiで編集できる)。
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
	void DrawWaterImGui();    // 水の大きさと見た目(WaterParams)だけを編集する(位置と角度は、反射が崩れるので固定)
#endif

	// 空と水(Renderable。値で持てば、RenderSystem が自動で描く)
	Skysphere skysphere_;
	Water water_;   // y = 0 の水面(plane.obj を寝かせたもの。位置と角度は固定、大きさだけ変えられる)

	MeteoriteManager meteoriteManager_;

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;
	bool showLandingArea_ = true;   // 着地範囲の四角を表示するか(ImGuiで切り替え)
	float farClip_ = 1000.0f;       // カメラが描く、いちばん遠い距離(Cameraの初期値100では、着地範囲を広げると奥が切れる)
};

#pragma once
#include <Engine.h>
#include "ResultStage.h"
#include "SeaStage.h"
#include "../UI/PopLogo.h"

// ゲームオーバー画面の背景と演出。
// - 海・空・太陽・船は SeaStage に任せる(タイトルと同じもの。置き方は GameOverStageConfig::kSettings。空は夕焼け、船は止まったまま)
// - ここで足すのは、ゲームオーバーだけのもの
//   - サメ: 船のまわりを、ぐるぐる回る
//   - ロゴ「ゲームオーバー」: 待ってから弾んで出る(PopLogo)。止まったら IsReady が true になり、ボタンが出る
class GameOverStage : public ResultStage {
public:
	void Initialize(Camera* camera) override;
	void Update(float deltaTime) override;
	void Draw() override;

	// ロゴが止まったら true
	bool IsReady() const override {
		return logo_.IsFinished();
	}

#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

private:
	// サメを、今の角度の位置に置き、進む向きを向ける
	void PlaceShark();

	SeaStage sea_;     // 海・空(夕焼け)・太陽・船
	PopLogo logo_;     // 「ゲームオーバー」のロゴ

	// 船のまわりを回るサメ
	// - ゲーム中のボスと同じ、魚のモデルを大きくして、同じ色に塗る
	Object3D shark_;
	float sharkAngle_ = 0.0f;   // 円の上の、今の角度(ラジアン。0 = 船の奥)
	float time_ = 0.0f;         // 経過秒(サメの上下の sin に渡す)
};

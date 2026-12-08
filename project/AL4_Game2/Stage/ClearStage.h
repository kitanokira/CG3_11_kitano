#pragma once
#include <Engine.h>
#include "ResultStage.h"
#include "SeaStage.h"
#include "../UI/TitleBubbles.h"
#include "../UI/PopLogo.h"

// クリア画面の背景と演出。
// - 海・空・太陽・船は SeaStage に任せる(タイトルと同じもの。置き方は ClearStageConfig::kSettings)
// - ここで足すのは、クリアだけのもの
//   - 倒したサメ: 腹を上にして浮かび、波に合わせて上下する
//   - 泡: 画面の下から上がっていく(タイトルと同じ TitleBubbles)
//   - ロゴ「ゲームクリア!」: 待ってから弾んで出る(PopLogo)。止まったら IsReady が true になり、ボタンが出る
class ClearStage : public ResultStage {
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
	SeaStage sea_;            // 海・空・太陽・船(船は右奥へ進んでいく)
	TitleBubbles bubbles_;    // 下から上がっていく泡
	PopLogo logo_;            // 「ゲームクリア!」のロゴ

	// 倒したサメ
	// - ゲーム中のボスと同じ、魚のモデルを大きくして、同じ色に塗る
	Object3D defeatedBoss_;

	float time_ = 0.0f;   // 経過秒(サメの上下の sin に渡す)
};

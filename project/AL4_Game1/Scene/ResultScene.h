#pragma once
#include<Engine.h>
#include"BaseScene.h"

class ResultScene : public BaseScene
{
public:
	ResultScene();
	~ResultScene() override;

	// 初期化
	void Initialize() override;

	// 更新
	void Update() override;

	// 描画
	void Draw() override;

	// 遷移演出まで含めてすべて終わったら true を返す(=シーン終了)
	bool IsFinished() const override;

	// 次のシーン（常に GameScene）を返す
	SceneID GetNextScene() const override;

private:
	// シーン終了(=ゲームシーンへ遷移)フラグ。
	// 遷移演出(transition_)がすべて終わった瞬間にtrueになる。
	bool finished_ = false;

	Camera camera_;

	SceneID nextScene_ = SceneID::kTitle;
};

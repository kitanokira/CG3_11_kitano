#pragma once
#include "BaseScene.h"
#include<Engine.h>
#include <memory>

class TitleScene : public BaseScene {
public:
	~TitleScene() override;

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
	

private:
	// シーン終了(=ゲームシーンへ遷移)フラグ。
	// 遷移演出(transition_)がすべて終わった瞬間にtrueになる。
	bool finished_ = false;
	//各シーンカメラ一つ
	Camera camera_;

	ObjModel* testModel_ = nullptr;   // 借りているだけ(持ち主はModelManager。deleteしない)
	std::unique_ptr<Object3D> testObject_;

	SceneID nextScene_ = SceneID::kGame;  // 次のシーン

};
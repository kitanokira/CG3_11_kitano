#pragma once
#include "BaseScene.h"
#include<Engine.h>
#include<memory>
#include"../Apple/AppleManager.h"
#include"../GameStats.h"

class Player;

class GameScene : public BaseScene {
public:
	GameScene();
	~GameScene() override;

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
	void DebugDraw();
	

private:
	// シーン終了(=ゲームシーンへ遷移)フラグ。
	// 遷移演出(transition_)がすべて終わった瞬間にtrueになる。
	bool finished_ = false;

	Camera camera_;

	std::unique_ptr<Player> player_;

	// リンゴの管理
	AppleManager appleManager_;
	//プレイの成績(スコア・コンボ)
	GameStats stats_;

};
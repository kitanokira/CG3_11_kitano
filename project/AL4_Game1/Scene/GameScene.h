#pragma once
#include "BaseScene.h"
#include<Engine.h>
#include<memory>
#include"../Apple/AppleManager.h"
#include"../GameStats.h"
#include "../Timer/Timer.h"
#include "../UI/NumberDisplay.h"
#include "../UI/ScorePopupManager.h"
#include "../UI/UIImage.h"
#include "../UI/GaugeBar.h"
#include "../Sky/SkyDome.h"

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
	// ゲームの進行状態
	enum class State {
		kCountdown, // 開始前のカウントダウン(3, 2, 1...)
		kPlaying,   // プレイ中
		kFinish,    // 終了演出(「FINISH!」表示など)
	};

	// 状態を切り替える(切り替えと同時にタイマーをセットし直す)
	void ChangeState(State next);

	// 状態ごとの更新
	void UpdateCountdown(float deltaTime);
	void UpdatePlaying(float deltaTime);
	void UpdateFinish(float deltaTime);

	void DebugDraw();
	

private:
	// シーン終了(=ゲームシーンへ遷移)フラグ。
	// 遷移演出(transition_)がすべて終わった瞬間にtrueになる。
	bool finished_ = false;

	//ゲームシーンのフェーズを表す
	State state_ = State::kCountdown;
	int lastWarningNumber_ = 0;     // 前のフレームで見せていた、残り時間の数字(切り替わりで警告音を鳴らすため)
	int lastCountdownNumber_ = 0;   // 前のフレームで見せていた、カウントダウンの数字(切り替わりで音を鳴らすため)
	Camera camera_;

	std::unique_ptr<Player> player_;

	std::unique_ptr<Object3D> ground_;   // 地面(作ると自動で描かれる)
	SkyDome skyDome_;                    // 背景の天球(ゆっくり回る)

	// リンゴの管理
	AppleManager appleManager_;
	//プレイの成績(スコア・コンボ)
	GameStats stats_;

	Timer stateTimer_;   // 今の状態の残り時間(状態が変わるたびに Start し直す)

	Timer feverTimer_;   // フィーバーの残り時間

	// ----- 画面に出す数字(UI) -----
	NumberDisplay timeDisplay_;        // 残り時間(画面上の中央)
	NumberDisplay scoreDisplay_;       // スコア(画面上の右)
	NumberDisplay countdownDisplay_;   // 開始前の 3, 2, 1(画面の中央に大きく)

	ScorePopupManager scorePopups_;    // リンゴを受けた場所に出る「＋100」などの表示

	UIImage startImage_;    // 「START!」(プレイ開始の直後に出る)
	UIImage finishImage_;   // 「FINISH!」(終了演出の間に出る)

	GaugeBar dashGauge_;    // ダッシュのゲージ(画面の左上)

	// ----- 操作ガイド(画面に出す、キーの絵) -----
	UIImage runIcon_;     // ダッシュのアイコン(ゲージの左)
	UIImage keyEnter_;    // ENTER(ゲージの右。ダッシュのキー)
	UIImage keyA_;        // A(画面の下。左へ移動)
	UIImage keyD_;        // D(画面の下。右へ移動)
	UIImage keySpace_;    // SPACE(画面の下。ジャンプ)

	UIImage feverFrame_;
};
#pragma once
#include <memory>
#include "Scene/BaseScene.h"

// アプリ(ゲーム側)が継承する土台。
// ループや初期化・終了処理はEngine::Runが持つので、アプリは中身だけ書く。
class Game {
public:
	virtual ~Game();

	virtual void Start() {}   // 読み込み・生成(最初に1回だけ)
	virtual void Update();    // 今のシーンのUpdateを呼ぶ(オーバーライドしたら、Game::Update()も呼ぶこと)
	virtual void Draw();      // 今のシーンのDrawを呼ぶ

	// ゲーム終了のリクエストが来ているか(Engine::Runが、毎フレーム見る)
	bool IsEndRequest() const { return endRequest_; }

protected:
	// ゲームを終わらせたいとき、Updateの中などから呼ぶ(子クラスだけが呼べる)
	void RequestEnd() { endRequest_ = true; }

	// シーンを設定する: 前のシーンのFinalize → 解放 → 新しいシーンのInitialize
	// (Updateの中から呼ぶと、動作中のシーンを解放してしまうので、Startの中だけで使うこと)
	void SetScene(std::unique_ptr<BaseScene> scene);

private:
	bool endRequest_ = false; // ゲーム終了フラグ
	std::unique_ptr<BaseScene> scene_;
};

#pragma once
#include <memory>

// アプリ(ゲーム側)が継承する土台。
// ループや初期化・終了処理はEngine::Runが持つので、アプリは中身だけ書く。
// シーンの管理は、SceneManager(シングルトン)に任せる。
class Game {
public:
	virtual ~Game() = default;

	virtual void Start() {}   // 読み込み・生成(最初に1回だけ)
	virtual void Update();    // SceneManagerのUpdateを呼ぶ(オーバーライドしたら、Game::Update()も呼ぶこと)
	virtual void Draw();      // SceneManagerのDrawを呼ぶ

	// ゲーム終了のリクエストが来ているか(Engine::Runが、毎フレーム見る)
	bool IsEndRequest() const { return endRequest_; }

protected:
	// ゲームを終わらせたいとき、Updateの中などから呼ぶ(子クラスだけが呼べる)
	void RequestEnd() { endRequest_ = true; }

private:
	bool endRequest_ = false; // ゲーム終了フラグ
};

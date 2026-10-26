#pragma once

// アプリ(ゲーム側)が継承する土台。
// Unityの MonoBehaviour(Start / Update)に近い考え方。
// ループや初期化・終了処理はEngine::Runが持つので、アプリは中身だけ書く。
class Game {
public:
	virtual ~Game() = default;

	virtual void Start() {}   // 読み込み・生成(最初に1回だけ)
	virtual void Update() {}  // 毎フレームの更新(ImGuiもここ)
	virtual void Draw() {}    // 毎フレームの描画の登録

	// ゲーム終了のリクエストが来ているか(Engine::Runが、毎フレーム見る)
	bool IsEndRequest() const { return endRequest_; }

protected:
	// ゲームを終わらせたいとき、Updateの中などから呼ぶ(子クラスだけが呼べる)
	void RequestEnd() { endRequest_ = true; }

private:
	bool endRequest_ = false; // ゲーム終了フラグ
};

#include <Windows.h>
#include <Engine.h>

// ゲーム側の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
class AL4Game : public Game {
public:
	// 最初に1回だけ: 読み込みと生成
	void Start() override {
		camera_.Initialize();
		ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
		LineDrawer::GetInstance()->SetCamera(&camera_);     // 線の描画で使うカメラ(最初に1回だけ)
		camera_.transform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -10.0f } };
	}

	// 毎フレーム: 更新
	void Update() override {
		camera_.Update();
	}

private:
	Camera camera_;
};

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<AL4Game>(L"AL4_Game1");

	return 0;
}

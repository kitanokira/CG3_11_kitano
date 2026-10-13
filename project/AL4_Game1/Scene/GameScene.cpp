#include"GameScene.h"

void GameScene::Initialize() {
	// 初期化処理
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

	//----------------------------------------------------------
}

void GameScene::Update() {

	//カメラ更新処理
	camera_.Update();
}

void GameScene::Draw() {
}

bool GameScene::IsFinished() const {
	return finished_;
}

// ゲームシーンの次はタイトル画面(TitleScene)へ。GameSceneへ直接は行かない。
SceneID GameScene::GetNextScene() const {
	return SceneID::kTitle;
}

GameScene ::~GameScene() = default;
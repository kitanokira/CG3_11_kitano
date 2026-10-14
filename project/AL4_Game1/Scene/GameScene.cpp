#include"GameScene.h"
#include"../Player/Player.h"

GameScene::GameScene() = default;

void GameScene::Initialize() {
	// 初期化処理
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

	//----------------------------------------------------------
	//プレイヤーの初期化
	player_ = std::make_unique<Player>();
	player_->Initialize(ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/bossEnemy/bossEnemy.obj"),
		ModelManager::GetInstance()->LoadModel("Engine/Resources/3D/suzanne.obj"));
}

void GameScene::Update() {
	//プレイヤー更新
	player_->Update();

	//カメラ更新処理
	camera_.Update();

#ifdef USE_IMGUI
	DebugDraw();
#endif
}

void GameScene::Draw() {
}

void GameScene::DebugDraw() {
	// デバッグ用の描画処理
	Collision::DrawDebug(player_->GetPlayerAABB(), 0x00ff00ff);
	Collision::DrawDebug(player_->GetBasketAABB(), 0xffff00ff);
}

//=============================================
bool GameScene::IsFinished() const {
	return finished_;
}

// ゲームシーンの次はタイトル画面(TitleScene)へ。GameSceneへ直接は行かない。
SceneID GameScene::GetNextScene() const {
	return SceneID::kTitle;
}

GameScene ::~GameScene() = default;
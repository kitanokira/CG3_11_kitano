#include"GameScene.h"
#include"../Player/Player.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

GameScene::GameScene() = default;

void GameScene::Initialize() {
	// 初期化処理
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,1.8f,-18.0f } };
	LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

	//----------------------------------------------------------
	//プレイヤーの初期化
	player_ = std::make_unique<Player>();
	player_->Initialize(ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/bossEnemy/bossEnemy.obj"),
		ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj"));

	//リンゴの管理(見た目は仮でスザンヌ。同じパスなら、読み直さずに同じモデルが返る)
	appleManager_.Initialize();
}

void GameScene::Update() {
	//プレイヤー更新
	player_->Update();

	//リンゴ更新(出現・落下・カゴとの判定は、プレイヤーを動かしたあとに行う)
	appleManager_.Update(TimeManager::GetDeltaTime(), *player_, stats_);


	ImGui::Begin("Game Stats");

	ImGui::DragFloat3("Camera Position", &camera_.transform_.translate.x, 0.1f);
	ImGui::SliderAngle("CameraRotateX", &camera_.transform_.rotate.x);
	ImGui::SliderAngle("CameraRotateY", &camera_.transform_.rotate.y);
	ImGui::SliderAngle("CameraRotateZ", &camera_.transform_.rotate.z);
	ImGui::End();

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
	//appleManager_.DebugDraw();

	// 成績の表示(文字を描く仕組みができるまでは、ImGuiで代用)
	ImGui::Begin("Game Stats");
	ImGui::Text("Score: %d", stats_.score);
	ImGui::Text("Combo: %d (max %d)", stats_.combo, stats_.maxCombo);
	ImGui::Text("Caught: %d", stats_.caughtCount);
	ImGui::Text("Apples: %d", static_cast<int>(appleManager_.GetCount()));
	ImGui::End();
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
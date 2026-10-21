#include"GameScene.h"
#include"../Player/Player.h"
#include"../GameConfig.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

GameScene::GameScene() = default;

void GameScene::Initialize() {
	// 初期化処理
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();

	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,3.0f,-25.0f } };
	CameraManager::GetInstance()->Register("main", &camera_);

	//----------------------------------------------------------
	//プレイヤーの初期化
	player_ = std::make_unique<Player>();
	player_->Initialize(ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/bossEnemy/bossEnemy.obj"),
		ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj"));

	//リンゴの管理(見た目は仮でスザンヌ。同じパスなら、読み直さずに同じモデルが返る)
	appleManager_.Initialize();

	// 手前(カメラ側)から、少し上と横の角度で照らす。向きは、光が進む方向
	Engine::SetDirectionalLight({ 1.0f, 1.0f, 1.0f, 1.0f }, Normalize({ 0.3f, -0.5f, 1.0f }), 1.0f);

	ChangeState(State::kCountdown);
}

void GameScene::Update() {
	const float deltaTime = TimeManager::GetDeltaTime();

	// 状態ごとの更新
	switch (state_) {
	case State::kCountdown: UpdateCountdown(deltaTime); break;
	case State::kPlaying:   UpdatePlaying(deltaTime);   break;
	case State::kFinish:    UpdateFinish(deltaTime);    break;
	}

	// フィーバーの開始依頼(金のリンゴを受けた)
	if (stats_.feverRequested) {
		stats_.feverRequested = false;
		stats_.isFever = true;
		feverTimer_.Start(GameConfig::kFeverTime);
	}

	// フィーバー中の更新
	if (stats_.isFever) {
		feverTimer_.Update(deltaTime);
		if (feverTimer_.IsFinished()) {
			stats_.isFever = false;
		}
	}

	// フィーバー中は、プレイヤーが速く動く
	player_->SetSpeedScale(stats_.isFever ? GameConfig::kFeverPlayerSpeedScale : 1.0f);

	// カメラ更新はどの状態でも行う
	camera_.Update();

#ifdef USE_IMGUI
	DebugDraw();
#endif
}

///============================================
// 状態ごとの更新
//カウントダウン中の更新
void GameScene::UpdateCountdown([[maybe_unused]] float deltaTime) {
	stateTimer_.Update(deltaTime);

	// カウントダウンが終わったら、プレイ中に切り替える
	if (stateTimer_.IsFinished()) {
		ChangeState(State::kPlaying);
	}
}

//プレイ中の更新
void GameScene::UpdatePlaying(float deltaTime) {
	player_->Update();
	appleManager_.Update(deltaTime, stateTimer_.GetProgress(), *player_, stats_);

	if (stats_.stunRequested) {                      // 腐ったリンゴを受けた
		stats_.stunRequested = false;                // 伝えたので下ろす
		player_->Stun(AppleConfig::kStunTime);
	}

	// プレイ時間のカウントダウン
	stateTimer_.Update(deltaTime);
	if (stateTimer_.IsFinished()) {
		ChangeState(State::kFinish);
	}

}

//終了演出中の更新
void GameScene::UpdateFinish([[maybe_unused]] float deltaTime) {

	stateTimer_.Update(deltaTime);
	if (stateTimer_.IsFinished()) {
		GameResult::lastStats = stats_;   // 成績を残してから
		finished_ = true;                 // 終わりにする
	}

}

void  GameScene::ChangeState(State next) {
	state_ = next;
	switch (next) {// 状態が変わった瞬間にタイマーをセットする
	case State::kCountdown: stateTimer_.Start(GameConfig::kCountdownTime); break;
	case State::kPlaying:   stateTimer_.Start(GameConfig::kPlayTime);      break;
	case State::kFinish:    stateTimer_.Start(GameConfig::kFinishTime);    break;
	}
}

//=============================================
// 描画
void GameScene::Draw() {
	//UIなどの2D描画をセット

}


void GameScene::DebugDraw() {

#ifdef USE_IMGUI

	// デバッグ用の描画処理
	Collision::DrawDebug(player_->GetPlayerAABB(), 0x00ff00ff);
	Collision::DrawDebug(player_->GetBasketAABB(), 0xffff00ff);
	appleManager_.DebugDraw();

	// 成績の表示(文字を描く仕組みができるまでは、ImGuiで代用)
	ImGui::Begin("Game Stats");
	ImGui::Text("Score: %d", stats_.score);
	ImGui::Text("Combo: %d (max %d)", stats_.combo, stats_.maxCombo);
	ImGui::Text("Caught: %d", stats_.caughtCount);
	ImGui::Text("Apples: %d", static_cast<int>(appleManager_.GetCount()));
	ImGui::Text("Stunned: %s", player_->IsStunned() ? "YES" : "no");
	ImGui::Text("Multiplier: x%.1f", stats_.GetComboMultiplier());

	ImGui::Separator();
	ImGui::DragFloat3("Camera Position", &camera_.transform_.translate.x, 0.1f);
	ImGui::SliderAngle("CameraRotateX", &camera_.transform_.rotate.x);
	ImGui::SliderAngle("CameraRotateY", &camera_.transform_.rotate.y);
	ImGui::SliderAngle("CameraRotateZ", &camera_.transform_.rotate.z);

	ImGui::Separator();
	ImGui::Text("State: %d  (0:Countdown 1:Playing 2:Finish)", static_cast<int>(state_));
	ImGui::Text("Time: %.1f", stateTimer_.GetRemaining());

	ImGui::End();
#endif
}

//=============================================
bool GameScene::IsFinished() const {
	return finished_;
}

// ゲームシーンの次はタイトル画面(TitleScene)へ。GameSceneへ直接は行かない。
SceneID GameScene::GetNextScene() const {
	return SceneID::kResult;
}

GameScene ::~GameScene() = default;
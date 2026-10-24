#include"GameScene.h"
#include"../Player/Player.h"
#include"../GameConfig.h"
#include"../Asset/GameResources.h"
#include <cmath>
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
		GameResources::GetModel(ModelID::NormalApple));

	//リンゴの管理(見た目は仮でスザンヌ。同じパスなら、読み直さずに同じモデルが返る)
	appleManager_.Initialize();

	// 手前(カメラ側)から、少し上と横の角度で照らす。向きは、光が進む方向
	Engine::SetDirectionalLight({ 1.0f, 1.0f, 1.0f, 1.0f }, Normalize({ 0.3f, -0.5f, 1.0f }), 1.0f);

	// ----- 数字の表示の準備 -----
	// 画面は 1280x720(左上が原点、Yは下向き)
	const uint32_t numbersTexture = static_cast<uint32_t>(GameResources::GetTexture(TextureID::Numbers));

	// 残り時間: 上の中央、2桁(99秒まで)
	timeDisplay_.Initialize(numbersTexture, 2);
	timeDisplay_.SetPosition({ 640.0f, 50.0f });
	timeDisplay_.SetDigitSize(56.0f);
	timeDisplay_.SetAlign(NumberDisplay::Align::kCenter);

	// スコア: 右上、6桁(999999点まで)。右端をそろえる
	scoreDisplay_.Initialize(numbersTexture, 6);
	scoreDisplay_.SetPosition({ 1240.0f, 50.0f });
	scoreDisplay_.SetDigitSize(40.0f);
	scoreDisplay_.SetAlign(NumberDisplay::Align::kRight);

	// カウントダウン: 画面の中央、1桁(3, 2, 1)
	countdownDisplay_.Initialize(numbersTexture, 1);
	countdownDisplay_.SetPosition({ 640.0f, 360.0f });
	countdownDisplay_.SetDigitSize(160.0f);
	countdownDisplay_.SetAlign(NumberDisplay::Align::kCenter);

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
	// ----- 残り時間 -----
	int remainingSeconds = 0;
	switch (state_) {
	case State::kCountdown:
		remainingSeconds = static_cast<int>(GameConfig::kPlayTime);   // 開始前は、プレイ時間をそのまま見せる
		break;
	case State::kPlaying:
		// 切り上げる: 残り 0.3秒 でも「1」と見せる(0 になるのは、本当に終わった瞬間)
		remainingSeconds = static_cast<int>(std::ceil(stateTimer_.GetRemaining()));
		break;
	case State::kFinish:
		remainingSeconds = 0;
		break;
	}
	timeDisplay_.SetValue(remainingSeconds);
	// 残り10秒以下は、赤にして、あせらせる(白い画像に色を掛けているので、赤くなる)
	timeDisplay_.SetColor(remainingSeconds <= 10 ? Vector4{ 1.0f, 0.2f, 0.2f, 1.0f } : Vector4{ 1.0f, 1.0f, 1.0f, 1.0f });
	timeDisplay_.Draw();

	// ----- スコア -----
	scoreDisplay_.SetValue(stats_.score);
	scoreDisplay_.Draw();

	// ----- カウントダウン(開始前だけ) -----
	if (state_ == State::kCountdown) {
		const float remaining = stateTimer_.GetRemaining();
		const int count = static_cast<int>(std::ceil(remaining));   // 2.3秒 → 3

		if (count >= 1) {
			// その数字になって、何秒たったか(0.0 ~ 1.0)
			const float elapsedInSecond = static_cast<float>(count) - remaining;
			// 出た瞬間は大きく(1.8倍)、1秒かけて、元の大きさ(1.0倍)に縮む
			countdownDisplay_.SetScale(1.0f + 0.8f * (1.0f - elapsedInSecond));
			countdownDisplay_.SetValue(count);
			countdownDisplay_.Draw();
		}
	}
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
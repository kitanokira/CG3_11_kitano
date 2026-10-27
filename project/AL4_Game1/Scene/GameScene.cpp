#include"GameScene.h"
#include"../Player/Player.h"
#include"../GameConfig.h"
#include"../Asset/GameResources.h"
#include"../Asset/GameAudio.h"
#include"../Angle/Angle.h"
#include <cmath>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

namespace {
	// 残り時間の警告演出(プレイ中に、残りがこの秒数以下になると始まる)
	constexpr int kWarningSeconds = 10;
	constexpr float kWarningShakeAngle = 8.0f;   // 揺れの大きさ(度。±この角度まで傾く)
	constexpr float kWarningShakeSpeed = 3.0f;   // 揺れの速さ(1秒あたりの往復回数)
	constexpr float kWarningPulseScale = 0.8f;   // 脈打つときに増える大きさ(1.0f+kWarningPulseScale)

	// START! / FINISH! の演出
	constexpr float kStartShowTime = 1.0f;    // START! を出している時間(秒)
	constexpr float kStartFadeTime = 0.3f;    // START! が、最後の何秒で透明になるか
	constexpr float kBannerPopTime = 0.25f;   // 出た瞬間の「ぽん」と大きく出る時間(秒)
	constexpr float kBannerPopScale = 0.5f;   // 出た瞬間に増える大きさ(0.5 = 1.5倍)

	// フィーバーのふち取り
	constexpr float kFeverFrameFadeIn = 0.3f;      // 出始めに、濃くなるまでの時間(秒)
	constexpr float kFeverFrameFadeOut = 1.0f;     // 終わる前の、消えていく時間(秒)
	constexpr float kFeverFramePulseSpeed = 5.0f;  // 脈打つ速さ(ラジアン/秒)
	constexpr float kFeverFramePulseDepth = 0.25f; // 脈打つ幅(0.25 なら、濃さが 0.75 ~ 1.0 を往復する)

	// 出てから elapsed 秒後の大きさ(最初は大きく、kBannerPopTime かけて、元の大きさへ)
	float BannerScale(float elapsed) {
		if (elapsed >= kBannerPopTime) {
			return 1.0f;
		}
		return 1.0f + kBannerPopScale * (1.0f - elapsed / kBannerPopTime);
	}

	// 操作ガイドの見た目
	constexpr float kGuidePressedScale = 1.15f;   // 押している間の大きさ
	constexpr float kGuideIdleAlpha = 0.65f;      // 押していないときの透け具合

	// キーの絵を1枚出す。押している間は、大きく、はっきり。押していないときは、少し透ける
	void DrawGuide(UIImage& image, bool isPressed) {
		image.SetScale(isPressed ? kGuidePressedScale : 1.0f);
		image.SetColor({ 1.0f, 1.0f, 1.0f, isPressed ? 1.0f : kGuideIdleAlpha });
		image.Draw();
	}
}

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
	player_->Initialize(GameResources::GetModel(ModelID::Player),
		GameResources::GetModel(ModelID::Basket));

	// 背景の天球(1秒に 0.02 ラジアン = 約 1.1度。ゲーム中は、気にならない、ゆっくりした速さ)
	skyDome_.Initialize(0.02f);

	// 地面: 上の面が、モデルの高さ 0 にあるので、kGroundY に置けば、足元に合う
	ground_ = std::make_unique<Object3D>(GameResources::GetModel(ModelID::Ground));
	ground_->transform.translation_.y = GameConfig::kGroundY;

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
	timeDisplay_.SetDigitSize(60.0f);
	timeDisplay_.SetAlign(NumberDisplay::Align::kCenter);

	// スコア: 右上、6桁(999999点まで)。右端をそろえる
	scoreDisplay_.Initialize(numbersTexture, 6);
	scoreDisplay_.SetPosition({ 1240.0f, 50.0f });
	scoreDisplay_.SetDigitSize(50.0f);
	scoreDisplay_.SetAlign(NumberDisplay::Align::kRight);

	// カウントダウン: 画面の中央、1桁(3, 2, 1)
	countdownDisplay_.Initialize(numbersTexture, 1);
	countdownDisplay_.SetPosition({ 640.0f, 360.0f });
	countdownDisplay_.SetDigitSize(160.0f);
	countdownDisplay_.SetAlign(NumberDisplay::Align::kCenter);

	// スコアの飛び出し表示(数字の画像と、「＋」の画像を渡す)
	scorePopups_.Initialize(numbersTexture, static_cast<uint32_t>(GameResources::GetTexture(TextureID::Plus)));

	// START! / FINISH!: 画面の中央(画像の2倍サイズで描いてあるので、半分の大きさで出す)
	startImage_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::Start)), { 512.0f, 128.0f });
	startImage_.SetPosition({ 640.0f, 330.0f });
	finishImage_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::Finish)), { 512.0f, 128.0f });
	finishImage_.SetPosition({ 640.0f, 330.0f });

	// ダッシュのゲージ: 左上。左に、あとで作るアイコンの場所(約 64px)を空けておく
	//   枠 320x36、中身 308x24(枠の内側に、左右 6px、上下 6px の余白)
	dashGauge_.Initialize(
		static_cast<uint32_t>(GameResources::GetTexture(TextureID::GaugeFrame)),
		static_cast<uint32_t>(GameResources::GetTexture(TextureID::GaugeFill)),
		{ 90.0f, 24.0f }, { 320.0f, 36.0f }, { 6.0f, 6.0f }, { 308.0f, 24.0f });

	// ----- 操作ガイドの準備 -----
	auto texture = [](TextureID id) { return static_cast<uint32_t>(GameResources::GetTexture(id)); };

	// ダッシュ: [走るアイコン] [ゲージ] [ENTER] を、左上に1列で並べる
	runIcon_.Initialize(texture(TextureID::RunIcon), { 80.0f, 80.0f });
	runIcon_.SetPosition({ 50.0f, 42.0f });
	keyEnter_.Initialize(texture(TextureID::KeyEnter), { 72.0f, 72.0f });
	keyEnter_.SetPosition({ 450.0f, 42.0f });

	// 移動(A / D)とジャンプ(SPACE): 画面の下、中央から少し離して置く
	keyA_.Initialize(texture(TextureID::KeyA), { 68.0f, 68.0f });
	keyA_.SetPosition({ 525.0f, 636.0f });
	keyD_.Initialize(texture(TextureID::KeyD), { 68.0f, 68.0f });
	keyD_.SetPosition({ 755.0f, 636.0f });
	keySpace_.Initialize(texture(TextureID::KeySpace), { 192.0f, 48.0f });
	keySpace_.SetPosition({ 640.0f, 694.0f });

	// フィーバーのふち取り: 画面いっぱい(1280x720)を、画面の中心に置く
	feverFrame_.Initialize(texture(TextureID::FeverFrame), { 1280.0f, 720.0f });
	feverFrame_.SetPosition({ 640.0f, 360.0f });

	ChangeState(State::kCountdown);

	GameAudio::PlayBGM(SoundID::BGM_Play,0.7f);
}

void GameScene::Update() {
	const float deltaTime = TimeManager::GetDeltaTime();

	// 状態ごとの更新
	switch (state_) {
	case State::kCountdown: UpdateCountdown(deltaTime); break;
	case State::kPlaying:   UpdatePlaying(deltaTime);   break;
	case State::kFinish:    UpdateFinish(deltaTime);    break;
	}

	// 出ている飛び出し表示を動かす(終了演出の間も、消えるまで動かす)
	scorePopups_.Update(deltaTime);

	// フィーバーの開始依頼(金のリンゴを受けた)
	if (stats_.feverRequested) {
		stats_.feverRequested = false;
		stats_.isFever = true;
		feverTimer_.Start(GameConfig::kFeverTime);
		GameAudio::PlaySE(SoundID::SE_Fever);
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

	// 天球を回して、カメラの位置に合わせる
	skyDome_.Update(deltaTime, camera_.GetTranslate());

#ifdef USE_IMGUI
	DebugDraw();
#endif
}

///============================================
// 状態ごとの更新
//カウントダウン中の更新
void GameScene::UpdateCountdown([[maybe_unused]] float deltaTime) {
	stateTimer_.Update(deltaTime);

	// 3、2、1 の数字が切り替わった瞬間だけ、音を鳴らす
	//   ・number: いま見せている数字(2.3秒 → 3)
	//   ・lastCountdownNumber_: 前のフレームの数字(同じ数字の間は、鳴らさない)
	const int number = static_cast<int>(std::ceil(stateTimer_.GetRemaining()));
	if (number >= 1 && number != lastCountdownNumber_) {
		GameAudio::PlaySE(SoundID::SE_Count,1.5f);
	}
	lastCountdownNumber_ = number;

	// カウントダウンが終わったら、プレイ中に切り替える
	if (stateTimer_.IsFinished()) {
		ChangeState(State::kPlaying);
	}
}

//プレイ中の更新
void GameScene::UpdatePlaying(float deltaTime) {
	player_->Update();
	appleManager_.Update(deltaTime, stateTimer_.GetProgress(), *player_, stats_);

	// 受けたリンゴの位置に、増えた点を出す
	for (const auto& event : appleManager_.TakeCaughtEvents()) {
		scorePopups_.Spawn(event.position, event.score, camera_);
		player_->OnCatchApple();   // ダッシュのゲージが増える

		// 金リンゴ(フィーバー開始)は、専用の音を鳴らすので、ここでは鳴らさない
		if (!stats_.feverRequested) {
			GameAudio::PlaySE(SoundID::SE_Catch,1.5f);
		}
	}

	if (stats_.stunRequested) {                      // 腐ったリンゴを受けた
		stats_.stunRequested = false;                // 伝えたので下ろす
		player_->Stun(AppleConfig::kStunTime);
		GameAudio::PlaySE(SoundID::SE_Rotten,1.2f);
	}

	// プレイ時間のカウントダウン
	stateTimer_.Update(deltaTime);

	// 残り時間が少ない間(kWarningSeconds 秒以下)、数字が切り替わった瞬間だけ、警告音を鳴らす
	//   ・number: 画面に見せている、残り秒数(切り上げ。残り 9.3秒 → 10)
	//   ・lastWarningNumber_: 前のフレームの数字(同じ数字の間は、鳴らさない)
	const int number = static_cast<int>(std::ceil(stateTimer_.GetRemaining()));
	if (number >= 1 && number <= kWarningSeconds && number != lastWarningNumber_) {
		GameAudio::PlaySE(SoundID::SE_Warning);
	}
	lastWarningNumber_ = number;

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
	case State::kPlaying:   stateTimer_.Start(GameConfig::kPlayTime);   GameAudio::PlaySE(SoundID::SE_Start,1.5f);  break;
	case State::kFinish:    stateTimer_.Start(GameConfig::kFinishTime); GameAudio::PlaySE(SoundID::SE_Finish,1.5f); break;
	}
}

//=============================================
// 描画
void GameScene::Draw() {

	if (stats_.isFever) {
		// ・elapsed: フィーバーが始まってから、何秒たったか
		// ・remaining: フィーバーが終わるまで、あと何秒か
		const float remaining = feverTimer_.GetRemaining();
		const float elapsed = GameConfig::kFeverTime - remaining;

		// 濃さ = 出始めの増え方 × 終わり際の減り方 × 脈打ち
		//   ・fadeIn: 0 → 1(出始めの kFeverFrameFadeIn 秒かけて)
		//   ・fadeOut: 1 → 0(終わる前の kFeverFrameFadeOut 秒かけて)
		//   ・pulse: (1 - kFeverFramePulseDepth) ~ 1.0 を、sin の波で往復する
		const float fadeIn = std::clamp(elapsed / kFeverFrameFadeIn, 0.0f, 1.0f);
		const float fadeOut = std::clamp(remaining / kFeverFrameFadeOut, 0.0f, 1.0f);
		const float pulse = 1.0f - kFeverFramePulseDepth * 0.5f * (1.0f + std::sin(elapsed * kFeverFramePulseSpeed));

		feverFrame_.SetColor({ 1.0f, 0.85f, 0.2f, fadeIn * fadeOut * pulse });   // 金色
		feverFrame_.Draw();
	}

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

	// 警告演出(プレイ中で、残りが kWarningSeconds 以下のときだけ)
	//   ・色: 赤にする(白い画像に色を掛けているので、赤く見える)
	//   ・脈打つ: 数字が切り替わった瞬間に大きくなり、1秒かけて元の大きさへ戻る
	//   ・揺れる: 数字全体が、左右に傾く(sin の波で、角度を往復させる)
	const bool isWarning = (state_ == State::kPlaying) && (remainingSeconds <= kWarningSeconds);
	if (isWarning) {
		const float remaining = stateTimer_.GetRemaining();

		// 今の秒の数字になってから、何秒たったか(0.0 ~ 1.0)。数字が切り替わるたびに 0 へ戻る
		const float elapsedInSecond = static_cast<float>(remainingSeconds) - remaining;
		timeDisplay_.SetScale(1.0f + kWarningPulseScale * (1.0f - elapsedInSecond));

		// 残り時間をそのまま波の入力に使う(1秒で、kWarningShakeSpeed 往復)
		timeDisplay_.SetRotation(DegToRad(kWarningShakeAngle) * std::sin(remaining * 2.0f * MyMath::kPi * kWarningShakeSpeed));

		timeDisplay_.SetColor({ 1.0f, 0.2f, 0.2f, 1.0f });
	}
	else {
		// 警告中でないときは、演出を元に戻す(終了後の「0」は、動かさずに赤だけにする)
		timeDisplay_.SetScale(1.0f);
		timeDisplay_.SetRotation(0.0f);
		const bool isFinished = (state_ == State::kFinish);
		timeDisplay_.SetColor(isFinished ? Vector4{ 1.0f, 0.2f, 0.2f, 1.0f } : Vector4{ 1.0f, 1.0f, 1.0f, 1.0f });
	}
	timeDisplay_.Draw();

	// ----- スコア -----
	scoreDisplay_.SetValue(stats_.score);
	scoreDisplay_.Draw();

	// ----- ダッシュのゲージ -----
	//   ふだんは水色、満タンで金色、ダッシュ中はオレンジ
	const float gaugeRatio = player_->GetDashGaugeRatio();
	Vector4 gaugeColor = { 0.3f, 0.85f, 1.0f, 1.0f };
	if (player_->IsDashing()) {
		gaugeColor = { 1.0f, 0.55f, 0.15f, 1.0f };
	}
	else if (gaugeRatio >= 1.0f) {
		gaugeColor = { 1.0f, 0.85f, 0.2f, 1.0f };
	}
	dashGauge_.SetRatio(gaugeRatio);
	dashGauge_.SetFillColor(gaugeColor);
	dashGauge_.Draw();

	// ----- 操作ガイド(終了演出では、消す) -----
	if (state_ != State::kFinish) {
		// 走るアイコンは、ダッシュ中だけ、少し大きくする(黒い絵なので、色は変えられない)
		runIcon_.SetScale(player_->IsDashing() ? kGuidePressedScale : 1.0f);
		runIcon_.Draw();

		DrawGuide(keyEnter_, Input::IsKeyDown(DIK_RETURN) || Input::IsKeyDown(DIK_NUMPADENTER));
		DrawGuide(keyA_, Input::IsKeyDown(DIK_A));
		DrawGuide(keyD_, Input::IsKeyDown(DIK_D));
		DrawGuide(keySpace_, Input::IsKeyDown(DIK_SPACE));
	}

	// ----- スコアの飛び出し表示 -----
	scorePopups_.Draw();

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

	// ----- START!(プレイ開始の直後だけ) -----
	if (state_ == State::kPlaying) {
		const float elapsed = GameConfig::kPlayTime - stateTimer_.GetRemaining();   // プレイが始まってからの秒数
		if (elapsed < kStartShowTime) {
			startImage_.SetScale(BannerScale(elapsed));
			// 最後の kStartFadeTime 秒で、だんだん透明にする
			const float remainingShow = kStartShowTime - elapsed;
			const float alpha = (remainingShow < kStartFadeTime) ? remainingShow / kStartFadeTime : 1.0f;
			startImage_.SetColor({ 1.0f, 1.0f, 1.0f, alpha });
			startImage_.Draw();
		}
	}

	// ----- FINISH!(終了演出の間) -----
	if (state_ == State::kFinish) {
		const float elapsed = GameConfig::kFinishTime - stateTimer_.GetRemaining();   // 終了演出が始まってからの秒数
		finishImage_.SetScale(BannerScale(elapsed));
		finishImage_.Draw();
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
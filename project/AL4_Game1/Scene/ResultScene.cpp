#include"ResultScene.h"
#include"../GameStats.h"
#include"../Asset/GameResources.h"
#include"../Asset/GameAudio.h"
#include<cmath>

#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

namespace {
	// メニューの見た目
	constexpr float kSelectedScale = 1.15f;         // 選んでいる項目の大きさ
	constexpr float kPulseScale = 0.05f;            // 選んでいる項目が、脈打つ幅
	constexpr float kPulseSpeed = 4.0f;             // 脈打つ速さ(ラジアン/秒)
	constexpr float kUnselectedBrightness = 0.5f;   // 選んでいない項目の明るさ
}

ResultScene::ResultScene() = default;

void  ResultScene::Initialize() {
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	CameraManager::GetInstance()->Register("main", &camera_);
	//----------------------------------------------------------
	// 手前(カメラ側)から、少し上と横の角度で照らす。向きは、光が進む方向
	Engine::SetDirectionalLight({ 1.0f, 1.0f, 1.0f, 1.0f }, Normalize({ 0.3f, -0.5f, 1.0f }), 1.0f);

	// 背景の天球(1秒に 0.04 ラジアン = 約 2.3度。タイトルと同じ速さ)
	skyDome_.Initialize(0.04f);

	// ----- スコアの表示の準備 -----
	// 画面の中央に、大きく出す。6桁(999999点まで)で、1桁 180px なら、幅は 1080px で、画面(1280px)に収まる
	const uint32_t numbersTexture = static_cast<uint32_t>(GameResources::GetTexture(TextureID::Numbers));
	scoreDisplay_.Initialize(numbersTexture, 6);
	scoreDisplay_.SetPosition({ 640.0f, 300.0f });
	scoreDisplay_.SetDigitSize(180.0f);
	scoreDisplay_.SetAlign(NumberDisplay::Align::kCenter);

	// 増え始める(この時点から、kCountUpTime 秒かけて、合計スコアまで増える)
	countTimer_.Start(kCountUpTime);

	// SCORE の文字: 数字の上
	scoreLabel_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::ScoreLabel)), { 256.0f, 64.0f });
	scoreLabel_.SetPosition({ 640.0f, 110.0f });

	// メニュー: 数字の下に、横に並べる
	restartImage_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::Restart)), { 320.0f, 80.0f });
	restartImage_.SetPosition({ 420.0f, 540.0f });
	titleImage_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::ToTitle)), { 320.0f, 80.0f });
	titleImage_.SetPosition({ 860.0f, 540.0f });

	GameAudio::PlayBGM(SoundID::BGM_Result,0.7f);
}



void ResultScene::Update() {
	//カメラ更新処理
	camera_.Update();

	const float deltaTime = TimeManager::GetDeltaTime();

	// 天球を回して、カメラの位置に合わせる
	skyDome_.Update(deltaTime, camera_.GetTranslate());

	if (!countTimer_.IsFinished()) {
		// 数字が増えている間
		countTimer_.Update(deltaTime);

		// SPACE か ENTER が押されたら、最後まで一気に進める(まだ、シーンは切り替えない)
		// Timer は時間を超えないように止まるので、全体の時間ぶんを足せば、必ず終わった状態になる
		if (Input::IsKeyTrigger(DIK_SPACE) || Input::IsKeyTrigger(DIK_RETURN)) {
			countTimer_.Update(kCountUpTime);
		}
	}
	else {
		// 数字が増え終わったあとだけ、メニューを操作できる
		menuTime_ += deltaTime;

		// 選ぶ(左・上・A・W で左の項目へ、右・下・D・S で右の項目へ)
		if (Input::IsKeyTrigger(DIK_LEFT) || Input::IsKeyTrigger(DIK_UP) ||
			Input::IsKeyTrigger(DIK_A) || Input::IsKeyTrigger(DIK_W)) {
			if (selected_ != MenuItem::kRestart) {
				GameAudio::PlaySE(SoundID::SE_Select);   // 項目が変わった時だけ鳴らす
			}
			selected_ = MenuItem::kRestart;
		}
		if (Input::IsKeyTrigger(DIK_RIGHT) || Input::IsKeyTrigger(DIK_DOWN) ||
			Input::IsKeyTrigger(DIK_D) || Input::IsKeyTrigger(DIK_S)) {
			if (selected_ != MenuItem::kToTitle) {
				GameAudio::PlaySE(SoundID::SE_Select);
			}
			selected_ = MenuItem::kToTitle;
		}

		// 決める(SPACE か ENTER)。選んでいる項目の行き先へ進む
		if (Input::IsKeyTrigger(DIK_SPACE) || Input::IsKeyTrigger(DIK_RETURN)) {
			GameAudio::PlaySE(SoundID::SE_Select);
			nextScene_ = (selected_ == MenuItem::kRestart) ? SceneID::kGame : SceneID::kTitle;
			finished_ = true;
		}
	}

	// 表示する値 = 合計スコア × イーズアウト(最初は速く、最後はゆっくり)の割合
	//   ・progress: 0.0 ~ 1.0(時間に比例して進む)
	//   ・1 - (1 - progress)^3: 最初は大きく増え、終わりに近づくほど、増え方が小さくなる(3乗)
	const float progress = countTimer_.GetProgress();
	const float eased = 1.0f - std::pow(1.0f - progress, 3.0f);
	scoreDisplay_.SetValue(static_cast<int>(static_cast<float>(GameResult::lastStats.score) * eased));

#ifdef USE_IMGUI
	ImGui::Begin("Result");
	ImGui::Text("Score: %d", GameResult::lastStats.score);
	ImGui::Text("Max Combo: %d", GameResult::lastStats.maxCombo);
	ImGui::Text("Caught: %d", GameResult::lastStats.caughtCount);
	ImGui::Text("SPACE: Title   R: Retry");
	ImGui::End();
#endif
}



void  ResultScene::Draw() {
	scoreLabel_.Draw();
	scoreDisplay_.Draw();

	// メニューは、数字が増え終わったあとだけ出す
	if (countTimer_.IsFinished()) {
		// 選んでいる項目は、ゆっくり脈打つ
		const float pulse = 1.0f + kPulseScale * std::sin(menuTime_ * kPulseSpeed);

		// 選んでいる方は、大きく脈打ち、明るい色のまま。選んでいない方は、元の大きさで、暗くする
		const bool restartSelected = (selected_ == MenuItem::kRestart);
		restartImage_.SetScale(restartSelected ? kSelectedScale * pulse : 1.0f);
		restartImage_.SetColor(restartSelected ? Vector4{ 1.0f, 1.0f, 1.0f, 1.0f }
			: Vector4{ kUnselectedBrightness, kUnselectedBrightness, kUnselectedBrightness, 1.0f });
		restartImage_.Draw();

		const bool titleSelected = !restartSelected;
		titleImage_.SetScale(titleSelected ? kSelectedScale * pulse : 1.0f);
		titleImage_.SetColor(titleSelected ? Vector4{ 1.0f, 1.0f, 1.0f, 1.0f }
			: Vector4{ kUnselectedBrightness, kUnselectedBrightness, kUnselectedBrightness, 1.0f });
		titleImage_.Draw();
	}
}


//=============================================
bool ResultScene::IsFinished() const {
	return finished_;
}

// ゲームシーンの次はタイトル画面(TitleScene)へ。GameSceneへ直接は行かない。
SceneID ResultScene::GetNextScene() const {
	return nextScene_;
}

ResultScene ::~ResultScene() = default;
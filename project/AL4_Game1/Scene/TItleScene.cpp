#include"TitleScene.h"
#include"../Asset/GameResources.h"
#include"../Asset/GameAudio.h"
#include<cmath>

namespace {
	// メニューの見た目(リザルト画面と同じ)
	constexpr float kSelectedScale = 1.15f;         // 選んでいる項目の大きさ
	constexpr float kPulseScale = 0.05f;            // 選んでいる項目が、脈打つ幅
	constexpr float kPulseSpeed = 4.0f;             // 脈打つ速さ(ラジアン/秒)
	constexpr float kUnselectedBrightness = 0.5f;   // 選んでいない項目の明るさ
}

void TitleScene::Initialize() {
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	CameraManager::GetInstance()->Register("main", &camera_);

	// 手前(カメラ側)から、少し上と横の角度で照らす。向きは、光が進む方向
	Engine::SetDirectionalLight({ 1.0f, 1.0f, 1.0f, 1.0f }, Normalize({ 0.3f, -0.5f, 1.0f }), 1.0f);
	//----------------------------------------------------------
	// 背景の天球(1秒に 0.04 ラジアン = 約 2.3度。約 2分40秒で、1周する)
	skyDome_.Initialize(0.04f);

	// 降り続けるリンゴの準備(画面全体に、ばらけさせて置く)
	appleRain_.Initialize();

	// ロゴ: 画像(1536x512)の半分の大きさで、画面の上の方に出す
	logo_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::TitleLogo)), { 768.0f, 256.0f });
	logo_.SetPosition({ 640.0f, 190.0f });

	// メニュー: 画像(512x128)を 400x100 で、ロゴの下に縦に並べる(間隔 130px)
	startImage_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::TitleStart)), { 400.0f, 100.0f });
	startImage_.SetPosition({ 640.0f, 450.0f });
	howToImage_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::TitleHowTo)), { 400.0f, 100.0f });
	howToImage_.SetPosition({ 640.0f, 580.0f });

	// 説明の画像: 画面いっぱい(1280x720)を、画面の中心に置く
	howToPage1_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::HowTo1)), { 1280.0f, 720.0f });
	howToPage1_.SetPosition({ 640.0f, 360.0f });
	howToPage2_.Initialize(static_cast<uint32_t>(GameResources::GetTexture(TextureID::HowTo2)), { 1280.0f, 720.0f });
	howToPage2_.SetPosition({ 640.0f, 360.0f });

	GameAudio::PlayBGM(SoundID::BGM_Title,0.7f);
}

void TitleScene::Update() {
	// 説明画面を出しているときは、そちらの操作だけを受け付ける
	if (howToPage_ != 0) {
		const bool confirm = Input::IsKeyTrigger(DIK_SPACE) || Input::IsKeyTrigger(DIK_RETURN);
		const bool next = Input::IsKeyTrigger(DIK_D) || Input::IsKeyTrigger(DIK_RIGHT);
		const bool back = Input::IsKeyTrigger(DIK_A) || Input::IsKeyTrigger(DIK_LEFT);

		if (Input::IsKeyTrigger(DIK_R)) {
			howToPage_ = 0;                          // タイトルへ戻る
			GameAudio::PlaySE(SoundID::SE_Select);
		}
		else if (howToPage_ == 1 && (confirm || next)) {
			howToPage_ = 2;                          // 1枚目 → 2枚目
			GameAudio::PlaySE(SoundID::SE_Select);
		}
		else if (howToPage_ == 2 && back) {
			howToPage_ = 1;                          // 2枚目 → 1枚目
			GameAudio::PlaySE(SoundID::SE_Select);
		}
		else if (howToPage_ == 2 && confirm) {
			howToPage_ = 0;                          // 2枚目の最後で決定 → タイトルへ
			GameAudio::PlaySE(SoundID::SE_Select);
		}

		camera_.Update();
		return;   // 後ろのリンゴと、メニューの操作は、止める
	}

	// リンゴを降らせる
	appleRain_.Update(TimeManager::GetDeltaTime());

	// 天球を回して、カメラの位置に合わせる
	skyDome_.Update(TimeManager::GetDeltaTime(), camera_.GetTranslate());

	menuTime_ += TimeManager::GetDeltaTime();

	// 選ぶ(上・W で上の項目へ、下・S で下の項目へ)
	// 項目が変わった時だけ、選択音を鳴らす
	if (Input::IsKeyTrigger(DIK_UP) || Input::IsKeyTrigger(DIK_W)) {
		if (selected_ != MenuItem::kStart) {
			GameAudio::PlaySE(SoundID::SE_Select);
		}
		selected_ = MenuItem::kStart;
	}
	if (Input::IsKeyTrigger(DIK_DOWN) || Input::IsKeyTrigger(DIK_S)) {
		if (selected_ != MenuItem::kHowTo) {
			GameAudio::PlaySE(SoundID::SE_Select);
		}
		selected_ = MenuItem::kHowTo;
	}

	// 決める(SPACE か ENTER): どちらの項目でも、決定音を鳴らす
	if (Input::IsKeyTrigger(DIK_SPACE) || Input::IsKeyTrigger(DIK_RETURN)) {
		GameAudio::PlaySE(SoundID::SE_Select);
		if (selected_ == MenuItem::kStart) {
			nextScene_ = SceneID::kGame;
			finished_ = true;
		}
		else {
			howToPage_ = 1;   // 説明の1枚目を開く
		}
	}

	//カメラ更新処理
	camera_.Update();
}

void TitleScene::Draw() {
	logo_.Draw();

	// 選んでいる方は、大きく脈打ち、明るい色のまま。選んでいない方は、元の大きさで、暗くする
	const float pulse = 1.0f + kPulseScale * std::sin(menuTime_ * kPulseSpeed);
	const Vector4 dark = { kUnselectedBrightness, kUnselectedBrightness, kUnselectedBrightness, 1.0f };
	const Vector4 bright = { 1.0f, 1.0f, 1.0f, 1.0f };

	const bool startSelected = (selected_ == MenuItem::kStart);
	startImage_.SetScale(startSelected ? kSelectedScale * pulse : 1.0f);
	startImage_.SetColor(startSelected ? bright : dark);
	startImage_.Draw();

	howToImage_.SetScale(startSelected ? 1.0f : kSelectedScale * pulse);
	howToImage_.SetColor(startSelected ? dark : bright);
	howToImage_.Draw();

	// 説明画面(出しているときだけ。画面いっぱいなので、後ろのメニューは隠れる)
	if (howToPage_ == 1) {
		howToPage1_.Draw();
	}
	else if (howToPage_ == 2) {
		howToPage2_.Draw();
	}
}

bool TitleScene::IsFinished() const {
	return finished_;
}

// タイトルの次はモード選択画面(SelectScene)へ。GameSceneへ直接は行かない。
SceneID TitleScene::GetNextScene() const {
	return nextScene_;
}

TitleScene::~TitleScene() = default;
#include"TitleScene.h"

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
	testModel_ = ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj");
	testObject_ =std::make_unique<Object3D>(testModel_);

	// 初期化処理
}

void TitleScene::Update() {


	if (Input::IsKeyTrigger(DIK_SPACE)) {
		nextScene_ = SceneID::kGame;
		finished_ = true;
	}

	//カメラ更新処理
	camera_.Update();
}

void TitleScene::Draw() {
}

bool TitleScene::IsFinished() const {
	return finished_;
}

// タイトルの次はモード選択画面(SelectScene)へ。GameSceneへ直接は行かない。
SceneID TitleScene::GetNextScene() const {
	return nextScene_;
}

TitleScene::~TitleScene() = default;
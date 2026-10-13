#include"TitleScene.h"

void TitleScene::Initialize() {
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

	//----------------------------------------------------------

	testModel_ = ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/needle_Body/needle_Body.obj");
	// 初期化処理
	testObject_ = std::make_unique<Object3D>(testModel_);
}

void TitleScene::Update() {


	if (Input::IsKeyTrigger(DIK_SPACE)) {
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
	return SceneID::kGame;
}

TitleScene::~TitleScene() = default;
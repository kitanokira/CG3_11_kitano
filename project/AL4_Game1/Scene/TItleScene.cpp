#include"TitleScene.h"

void TitleScene::Initialize() {
	//---------------------------------------------------------基本セットこれがないと何もできない
	//カメラが優先
	camera_.Initialize();
	ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

	//----------------------------------------------------------


	// 初期化処理
}

void TitleScene::Update() {


	if (Input::IsKeyTrigger(DIK_SPACE)) {
		nextScene_ = SceneID::kTitle;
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
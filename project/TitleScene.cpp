#include "TitleScene.h"

void TitleScene::Initialize() {
	const uint32_t texture = static_cast<uint32_t>(Engine::LoadTexture(GetEngineResourcePath("2D/uvChecker.png")));
	// 画面の中央に置く(アンカー(0.5, 0.5)=画像の中心)
	sprite_.reset(Sprite::Create(texture, { 640.0f, 360.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f }));
}

void TitleScene::Update() {
	// ENTERキーで、ゲームプレイシーンを予約する(名前だけ渡す。切り替えは、次のUpdateの頭)
	if (Input::IsKeyTrigger(DIK_RETURN)) {
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}
}

void TitleScene::Draw() {
	sprite_->Draw();   // 「描いてほしい」とSpriteBatcherに登録する
}

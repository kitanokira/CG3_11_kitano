#include "GameResources.h"

void GameResources::LoadAll() {
	// ===== 画像 =====
	// ※ ファイルが無いと止まるので、画像ができた行から有効にすること
	textures_[TextureID::Numbers] = Engine::LoadTexture("AL4_Game1/Resources/2D/numbers.png");

	// ===== モデル =====
	ModelManager* modelManager = ModelManager::GetInstance();
	models_[ModelID::NormalApple] = modelManager->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj");
	models_[ModelID::RottenApple] = modelManager->LoadModel("AL4_Game1/Resources/3D/Apple/RottenApple.obj");
	models_[ModelID::GoldenApple] = modelManager->LoadModel("AL4_Game1/Resources/3D/Apple/GoldenApple.obj");
}

int GameResources::GetTexture(TextureID id) {
	// 読み込んでいないIDを渡すと例外になる(LoadAll に足し忘れていないか確認する)
	return textures_.at(id);
}

ObjModel* GameResources::GetModel(ModelID id) {
	return models_.at(id);
}

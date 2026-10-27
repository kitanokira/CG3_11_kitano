#include "GameResources.h"

void GameResources::LoadAll() {
	// ===== 画像 =====
	// ※ ファイルが無いと止まるので、画像ができた行から有効にすること
	textures_[TextureID::Numbers] = Engine::LoadTexture("AL4_Game1/Resources/2D/numbers.png");
	textures_[TextureID::Plus] = Engine::LoadTexture("AL4_Game1/Resources/2D/plus.png");
	textures_[TextureID::Start] = Engine::LoadTexture("AL4_Game1/Resources/2D/start.png");
	textures_[TextureID::Finish] = Engine::LoadTexture("AL4_Game1/Resources/2D/finish.png");
	textures_[TextureID::Restart] = Engine::LoadTexture("AL4_Game1/Resources/2D/restart.png");
	textures_[TextureID::ToTitle] = Engine::LoadTexture("AL4_Game1/Resources/2D/to_title.png");
	textures_[TextureID::ScoreLabel] = Engine::LoadTexture("AL4_Game1/Resources/2D/score_label.png");
	textures_[TextureID::GaugeFrame] = Engine::LoadTexture("AL4_Game1/Resources/2D/gauge_frame.png");
	textures_[TextureID::GaugeFill] = Engine::LoadTexture("AL4_Game1/Resources/2D/gauge_fill.png");
	textures_[TextureID::RunIcon] = Engine::LoadTexture("AL4_Game1/Resources/2D/run.png");
	textures_[TextureID::KeyA] = Engine::LoadTexture("AL4_Game1/Resources/2D/bottonA.png");
	textures_[TextureID::KeyD] = Engine::LoadTexture("AL4_Game1/Resources/2D/bottonD.png");
	textures_[TextureID::KeySpace] = Engine::LoadTexture("AL4_Game1/Resources/2D/space.png");
	textures_[TextureID::KeyEnter] = Engine::LoadTexture("AL4_Game1/Resources/2D/enter.png");
	textures_[TextureID::TitleLogo] = Engine::LoadTexture("AL4_Game1/Resources/2D/title_logo.png");
	textures_[TextureID::TitleStart] = Engine::LoadTexture("AL4_Game1/Resources/2D/title_start.png");
	textures_[TextureID::TitleHowTo] = Engine::LoadTexture("AL4_Game1/Resources/2D/title_howto.png");
	textures_[TextureID::HowTo1] = Engine::LoadTexture("AL4_Game1/Resources/2D/howto_1.png");
	textures_[TextureID::HowTo2] = Engine::LoadTexture("AL4_Game1/Resources/2D/howto_2.png");
	textures_[TextureID::Sparkle] = Engine::LoadTexture("AL4_Game1/Resources/2D/sparkle.png");
	textures_[TextureID::Dust] = Engine::LoadTexture("AL4_Game1/Resources/2D/dust.png");
	textures_[TextureID::FeverFrame] = Engine::LoadTexture("AL4_Game1/Resources/2D/fever_frame.png");

	// ===== モデル =====
	ModelManager* modelManager = ModelManager::GetInstance();
	models_[ModelID::NormalApple] = modelManager->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj");
	models_[ModelID::RottenApple] = modelManager->LoadModel("AL4_Game1/Resources/3D/Apple/RottenApple.obj");
	models_[ModelID::GoldenApple] = modelManager->LoadModel("AL4_Game1/Resources/3D/Apple/GoldenApple.obj");
	models_[ModelID::Player] = modelManager->LoadModel("AL4_Game1/Resources/3D/Player/player.obj");
	models_[ModelID::Basket] = modelManager->LoadModel("AL4_Game1/Resources/3D/Basket/basket.obj");
	models_[ModelID::Ground] = modelManager->LoadModel("AL4_Game1/Resources/3D/Ground/ground.obj");
	models_[ModelID::Sky] = modelManager->LoadModel("AL4_Game1/Resources/3D/Sky/sky.obj");
}

int GameResources::GetTexture(TextureID id) {
	// 読み込んでいないIDを渡すと例外になる(LoadAll に足し忘れていないか確認する)
	return textures_.at(id);
}

ObjModel* GameResources::GetModel(ModelID id) {
	return models_.at(id);
}

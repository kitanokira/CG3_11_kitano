#include"Game.h"

void AL4Game::Start() {
	sceneManager_ = std::make_unique<SceneManager>();
	sceneManager_->Initialize();
}

void  AL4Game::Update() {

	sceneManager_->Update();
}

void  AL4Game::Draw() {
	sceneManager_->Draw();
}

AL4Game::~AL4Game() {
}
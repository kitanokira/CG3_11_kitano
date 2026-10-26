#include "Game.h"

Game::~Game() {
	if (scene_) {
		scene_->Finalize();
	}
}

void Game::Update() {
	if (scene_) {
		scene_->Update();
	}
}

void Game::Draw() {
	if (scene_) {
		scene_->Draw();
	}
}

void Game::SetScene(std::unique_ptr<BaseScene> scene) {
	if (scene_) {
		scene_->Finalize();
	}
	scene_ = std::move(scene);
	if (scene_) {
		scene_->Initialize();
	}
}

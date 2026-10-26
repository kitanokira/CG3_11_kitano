#include "Game.h"
#include "Scene/SceneManager.h"

void Game::Update() {
	SceneManager::GetInstance()->Update();
}

void Game::Draw() {
	SceneManager::GetInstance()->Draw();
}

#include "AppleManager.h"
#include "../GameConfig.h"
#include "../Player/Player.h"
#include "NormalApple.h"
#include <algorithm>

void AppleManager::Initialize() {
	appleModel_ = ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj");
	apples_.clear();
	spawnTimer_ = 0.0f;
}

void AppleManager::Update(float deltaTime, const Player& player, GameStats& stats) {
	// 一定時間ごとに、1個出す
	spawnTimer_ += deltaTime;
	if (spawnTimer_ >= GameConfig::kAppleSpawnInterval) {
		spawnTimer_ -= GameConfig::kAppleSpawnInterval;
		Spawn();
	}

	// 全員を動かす
	for (auto& apple : apples_) {
		apple->Update(deltaTime);
	}

	// 全員が動いたあとで、カゴとの判定
	CheckCollisions(player, stats);

	// 地面に落ちたもの(受けたものは、すでにIsDead)
	// 判定を先に行うので、地面に着くのと同じフレームでカゴに入れば、受けたことになる
	for (auto& apple : apples_) {
		if (!apple->IsDead() && apple->HasLanded()) {
			apple->OnLanded(stats);
			apple->Kill();
		}
	}

	// 消す印がついたものを、まとめて消す(Object3Dも、自動で描画の一覧から外れる)
	std::erase_if(apples_, [](const std::unique_ptr<BaseApple>& apple) { return apple->IsDead(); });
}

void AppleManager::DebugDraw() const {
	for (const auto& apple : apples_) {
		Collision::DrawDebug(apple->GetSphere(), 0xff0000ff);
	}
}

void AppleManager::Spawn() {
	// 左右の端の中で、ランダムなXから落とす
	std::uniform_real_distribution<float> distribution(-GameConfig::kAreaHalfWidth, GameConfig::kAreaHalfWidth);
	const Vector3 position = { distribution(random_), GameConfig::kAppleSpawnY, 0.0f };
	apples_.push_back(std::make_unique<NormalApple>(appleModel_, position));
}

void AppleManager::CheckCollisions(const Player& player, GameStats& stats) {
	const Collision::AABB basket = player.GetBasketAABB();

	for (auto& apple : apples_) {
		if (apple->IsDead()) {
			continue;
		}

		// カゴで受けた
		if (Collision::IsCollision(basket, apple->GetSphere())) {
			apple->OnCaught(stats);
			apple->Kill();
		}
		// 体に当たったときの処理(弾く)は、腐ったリンゴを作る日に追加する
	}
}

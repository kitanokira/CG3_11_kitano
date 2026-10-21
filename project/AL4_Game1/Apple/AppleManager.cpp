#include "AppleManager.h"
#include "../GameConfig.h"
#include "../Player/Player.h"
#include "NormalApple.h"
#include"RottenApple.h"
#include <algorithm>
#include <cmath>

void AppleManager::Initialize() {
	appleModel_ = ModelManager::GetInstance()->LoadModel("AL4_Game1/Resources/3D/Apple/NormalApple.obj");
	apples_.clear();
	spawnTimer_ = 0.0f;
}

void AppleManager::Update(float deltaTime, float difficulty, const Player& player, GameStats& stats) {
	// 終盤は「ラッシュ」(大量に出る稼ぎ時)。それまでは、開始値 → 終了値へ、なめらかに変える
	const bool isRush = difficulty >= AppleConfig::kRushStartProgress;//現在の割合と比較

	const float interval = isRush ? AppleConfig::kRushSpawnInterval//ラッシュ時の速度に固定
		: std::lerp(AppleConfig::kSpawnIntervalStart, AppleConfig::kSpawnIntervalEnd, difficulty);//速度を滑らかに上げていく

	// 一定時間ごとに、1個出す
	spawnTimer_ += deltaTime;
	if (spawnTimer_ >= interval) {
		spawnTimer_ -= interval;
		Spawn(difficulty);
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
		if (!apple->IsDead() && apple->IsAirborne() && apple->HasLanded()) {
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

void AppleManager::Spawn(float difficulty) {
	// 左右の端の中で、ランダムなXから落とす
	std::uniform_real_distribution<float> distribution(-GameConfig::kAreaHalfWidth, GameConfig::kAreaHalfWidth);
	const Vector3 position = { distribution(random_), AppleConfig::kSpawnY, 0.0f };

	// 腐ったリンゴの割合(ラッシュ中は、少なくする)
	const bool isRush = difficulty >= AppleConfig::kRushStartProgress;
	const float rottenRate = isRush ? AppleConfig::kRushRottenRate
		: std::lerp(AppleConfig::kRottenRateStart, AppleConfig::kRottenRateEnd, difficulty);

	std::unique_ptr<BaseApple> apple;
	std::uniform_real_distribution<float> roll(0.0f, 1.0f);//抽選

	if (roll(random_) < rottenRate) {
		apple = std::make_unique<RottenApple>(appleModel_, position);   // 腐ったリンゴ
	}
	else {
		apple = std::make_unique<NormalApple>(appleModel_, position);   // 通常のリンゴ
    }
	// 落下の速さは、出すときの難易度で決める(ラッシュ中も、終盤の速さのまま)
	apple->SetFallSpeed(std::lerp(AppleConfig::kFallSpeedStart, AppleConfig::kFallSpeedEnd, difficulty));
	apples_.push_back(std::move(apple));
}

void AppleManager::CheckCollisions(const Player& player, GameStats& stats) {
	const Collision::AABB basket = player.GetBasketAABB();
	const Collision::AABB body = player.GetPlayerAABB();

	for (auto& apple : apples_) {
		// CheckCollisions の中: 落ちていないリンゴは、受けられない
		if (apple->IsDead() || !apple->IsAirborne()) {
			continue;
		}
		const Collision::Sphere sphere = apple->GetSphere();//リンゴの判定

		// カゴで受けた
		if (Collision::IsCollision(basket, sphere)) {                   // カゴを先に
			apple->OnCaught(stats);
			apple->Kill();
		}
		else if (apple->IsFalling()&&Collision::IsCollision(body, sphere)) {              // 当たらなければ体
			apple->Bounce(player.GetPosition());
		}
		// 体に当たったときの処理(弾く)は、腐ったリンゴを作る日に追加する
	}
}

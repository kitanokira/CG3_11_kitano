#include "AppleManager.h"
#include "../GameConfig.h"
#include "../Player/Player.h"
#include "NormalApple.h"
#include"RottenApple.h"
#include"GoldenApple.h"
#include"../Asset/GameResources.h"
#include"../Asset/GameAudio.h"
#include <algorithm>
#include <cmath>

void AppleManager::Initialize() {
	appleModel_ = GameResources::GetModel(ModelID::NormalApple);
	rottenModel_ = GameResources::GetModel(ModelID::RottenApple);
	goldenModel_ = GameResources::GetModel(ModelID::GoldenApple);
	apples_.clear();
	spawnTimer_ = 0.0f;
	nextGoldIndex_ = 0;
}

void AppleManager::Update(float deltaTime, float difficulty,Player& player, GameStats& stats) {
	const bool isFever = stats.isFever;
	// 終盤は「ラッシュ」(大量に出る稼ぎ時)。それまでは、開始値 → 終了値へ、なめらかに変える
	const bool isRush = difficulty >= AppleConfig::kRushStartProgress;//現在の割合と比較

	// 出現の間隔
	float interval = std::lerp(AppleConfig::kSpawnIntervalStart, AppleConfig::kSpawnIntervalEnd, difficulty);

	if (isRush) {
		interval = AppleConfig::kRushSpawnInterval;
	}
	if (isFever) {
		interval = AppleConfig::kFeverSpawnInterval;
	}

	// 決まった時刻に、金のリンゴを出す(フィーバー中は、出さずに待つ)
	if (!isFever && nextGoldIndex_ < std::size(AppleConfig::kGoldSpawnProgress)
		&& difficulty >= AppleConfig::kGoldSpawnProgress[nextGoldIndex_]) { //フィーバーでない＆ゴールドインデックスが出現数より大きくない&指定の出現時間を超えたか？
		SpawnGold(difficulty);
		++nextGoldIndex_;
	}

	// 一定時間ごとに、1個出す
	spawnTimer_ += deltaTime;
	if (spawnTimer_ >= interval) {
		spawnTimer_ -= interval;
		Spawn(difficulty,stats.isFever);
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

//==========================================================================
void AppleManager::DebugDraw() const {
	for (const auto& apple : apples_) {
		Collision::DrawDebug(apple->GetSphere(), 0xff0000ff);
	}
}

void AppleManager::Spawn(float difficulty, bool isFever) {
	// 左右の端の中で、ランダムなXから落とす
	std::uniform_real_distribution<float> distribution(-GameConfig::kAreaHalfWidth, GameConfig::kAreaHalfWidth);
	const Vector3 position = { distribution(random_), AppleConfig::kSpawnY, 0.0f };

	// 腐ったリンゴの割合(ラッシュ中は、少なくする)
	const bool isRush = difficulty >= AppleConfig::kRushStartProgress;
	float rottenRate = isRush ? AppleConfig::kRushRottenRate
		: std::lerp(AppleConfig::kRottenRateStart, AppleConfig::kRottenRateEnd, difficulty);

	std::unique_ptr<BaseApple> apple;
	std::uniform_real_distribution<float> roll(0.0f, 1.0f);//抽選

	if (isFever) {
		rottenRate = 0.0f;
	}

	if (roll(random_) < rottenRate) {
		apple = std::make_unique<RottenApple>(rottenModel_, position);   // 腐ったリンゴ
	}
	else {
		apple = std::make_unique<NormalApple>(appleModel_, position);   // 通常のリンゴ
	}
	// 落下の速さは、出すときの難易度で決める(ラッシュ中も、終盤の速さのまま)
	apple->SetFallSpeed(std::lerp(AppleConfig::kFallSpeedStart, AppleConfig::kFallSpeedEnd, difficulty));
	apples_.push_back(std::move(apple));
}

void AppleManager::SpawnGold(float difficulty) {
	std::uniform_real_distribution<float> distribution(-GameConfig::kAreaHalfWidth, GameConfig::kAreaHalfWidth);
	const Vector3 position = { distribution(random_), AppleConfig::kSpawnY, 0.0f };

	std::unique_ptr<BaseApple> apple = std::make_unique<GoldenApple>(goldenModel_, position);
	apple->SetFallSpeed(std::lerp(AppleConfig::kFallSpeedStart, AppleConfig::kFallSpeedEnd, difficulty));
	apples_.push_back(std::move(apple));
	GameAudio::PlaySE(SoundID::SE_SpawnGolden,2.5f);
}

std::vector<AppleManager::CaughtEvent> AppleManager::TakeCaughtEvents() {
	// 中身を渡して、自分は空になる(swap)
	std::vector<CaughtEvent> events;
	events.swap(caughtEvents_);
	return events;
}

//==========================================================================
void AppleManager::CheckCollisions(Player& player, GameStats& stats) {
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
			// OnCaught の前後で、スコアの差を見る(リンゴの種類のクラスは、直さなくていい)
			const int scoreBefore = stats.score;
			apple->OnCaught(stats);
			const int gained = stats.score - scoreBefore;

			// 点が増えたときだけ記録する(腐ったリンゴは、増えないので、記録しない)
			if (gained > 0) {
				caughtEvents_.push_back({ sphere.center, gained });
			}
			apple->Kill();
		}
		else if (Collision::IsCollision(body, sphere)) {              // 当たらなければ体
			// リンゴの中心が、体の中心より下なら、足元に当たった
			const bool belowCenter = sphere.center.y < (body.min.y + body.max.y) * 0.5f;

			if (apple->CanBeStomped() && player.IsDescending() && belowCenter) {
				apple->Kill();    // 踏んで、潰す
				player.Stomp();   // 小ジャンプ
			}
			else {
				apple->Bounce(player.GetPosition());   // 今までどおり、弾く
			}

			// 体に当たったときの処理(弾く)は、腐ったリンゴを作る日に追加する
		}
	}

}
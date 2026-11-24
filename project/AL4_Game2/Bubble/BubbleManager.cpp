#include"BubbleManager.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include"../Util/RangeIndicator.h"
#include <iterator>

namespace {
	float GetChainMultiplier(size_t chainCount) {
		const size_t tableSize = std::size(BubbleConfig::kChainMultipliers);

		//表にある回数より多い場合は、最後の値を使う
		const size_t index=(chainCount<=tableSize)? chainCount - 1 : tableSize - 1;
		return BubbleConfig::kChainMultipliers[index];
	}

	//爆発一回分の情報作成
	Blast MakeBlast(const Vector3&center,size_t chainCount) {
		const float damage = GetChainMultiplier(chainCount) * BubbleConfig::kExplosionDamage;
		return{ center,BubbleConfig::kExplosionRadius ,damage };
	}
}

void BubbleManager::Initialize(ObjModel* bubbleModel, RangeIndicator* indicator){

	//敵の数と同じだけの泡を作っておく
	bubbles_.Create(EnemyConfig::kPoolSize, bubbleModel);
	explosions_.Create(EffectConfig::kExplosionPoolSize, bubbleModel);

	indicator_ = indicator;
}

void BubbleManager::Update(float deltaTime) {
	for(const auto&bubble:bubbles_){ 
		bubble->Update();

		if (indicator_ != nullptr && bubble->IsActive()) {
			indicator_->DrawCircle(bubble->GetPosition(), BubbleConfig::kExplosionRadius, BubbleConfig::kRangeColor);
		}
	}
	for (const auto&explosion:explosions_) {
		explosion->Update(deltaTime);
	}
}

void BubbleManager::Capture(Enemy* enemy) {
	//空いてる泡を一つ取り出して敵を閉じ込める。
	if (Bubble*bubble=bubbles_.FindInactive()) {
		bubble->Capture(enemy);
	}
}

std::vector<Blast> BubbleManager::Pop(Bubble* firstBubble) {
	//爆発が起きる順番に並べた列
	// 先頭から1つずつ見ていき、その範囲にあった泡を割って、列の後ろに足していく。
	// 列を最後まで見終えたら、連鎖の終わり。
	// 破裂済みの泡は、もう巻き込まれないので、1つの泡が列に入るのは1回だけ。泡の数は決まっているので、必ず終わる。

	std::vector<Blast> blasts;
	if (firstBubble == nullptr || !firstBubble->IsActive()) {
		return blasts;
	}

	blasts.push_back(MakeBlast(firstBubble->GetPosition(), 1));
	firstBubble->Burst();

	for (size_t i = 0; i < blasts.size(); ++i) {
		// コピーで受け取る(下の push_back で、vector の中身が引っ越すことがあるので、参照では持たない)
		const Vector3 center = blasts[i].center;

		// 爆発の演出(空きがなければ、演出だけ省く)
		if (Explosion* explosion = explosions_.FindInactive()) {
			explosion->Start(center, BubbleConfig::kExplosionRadius);
		}

		//爆発の範囲にある。、ほかの泡を巻き込む(連鎖)
		const Collision::Sphere explosionArea = GameUtil::MakeCollider(center, BubbleConfig::kExplosionRadius);
		for (const auto& bubble : bubbles_) {
			if (bubble->IsActive() && IsCollision(explosionArea, bubble->GetCollider())) {
				// 今の列の長さ + 1 = この爆発が、何回目か
				blasts.push_back(MakeBlast(bubble->GetPosition(), blasts.size() + 1));
				bubble->Burst();
			}
		}
	}

	return blasts;
}

void BubbleManager::RemoveEmptyBubbles() {
	for (const auto& bubble : bubbles_) {
		if (bubble->IsActive() && !bubble->IsEnemyAlive()) {
			bubble->Burst(); // 中の敵は、もういないので、泡が消えるだけ
		}
	}
}
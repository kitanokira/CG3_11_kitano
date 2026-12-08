#include"BubbleManager.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include "../Util/GameSound.h"
#include"../Util/RangeIndicator.h"
#include <algorithm>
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

	// 泡が割れたときの水しぶきの、パーティクルのグループを作って、粒の見た目を決める
	// - 値は GameConfig.h の BubbleConfig::Splash
	// - Normal = ふつうに重ねる(Add だと白く光りすぎて、水らしく見えないため)
	void CreateSplashParticle() {
		using namespace BubbleConfig::Splash;
		ParticleManager* particleManager = ParticleManager::GetInstance();
		particleManager->CreateParticleGroup(kParticleGroup, GetEngineResourcePath(kTexture), kMaxParticles);

		auto& settings = particleManager->GetSettings(kParticleGroup);
		settings.spawnRange = kSpawnRange;
		settings.useRadialVelocity = true;   // 横の速さは、上から見て円形に散らばる向きで決める
		settings.radialSpeedMin = kRadialSpeedMin;
		settings.radialSpeedMax = kRadialSpeedMax;
		settings.velocityMin = { 0.0f, kUpSpeedMin, 0.0f };   // x・z は円形の計算で決まるので使われない
		settings.velocityMax = { 0.0f, kUpSpeedMax, 0.0f };
		settings.gravity = { 0.0f, kGravity, 0.0f };
		settings.lifeTimeMin = kLifeTimeMin;
		settings.lifeTimeMax = kLifeTimeMax;
		settings.startSize = kStartSize;
		settings.endSize = kEndSize;
		settings.useRandomColor = false;   // 下の色を使う
		settings.startColor = kStartColor;
		settings.endColor = kEndColor;
		settings.blendMode = kBlendModeNormal;
	}
}

void BubbleManager::Initialize(ObjModel* bubbleModel, RangeIndicator* indicator){

	//敵の数と同じだけの泡を作っておく
	bubbles_.Create(EnemyConfig::kPoolSize, bubbleModel);
	explosions_.Create(EffectConfig::kExplosionPoolSize, bubbleModel);

	indicator_ = indicator;

	// 演出の予定は、泡の数より多くはならない(1つの泡が割れるのは1回だけ)。先に場所を取っておく
	pendingEffects_.reserve(EnemyConfig::kPoolSize);

	CreateSplashParticle();
}

void BubbleManager::Finalize() {
	// 名前で登録したグループは、消さないと、次にシーンを作ったときに名前がぶつかる
	ParticleManager::GetInstance()->RemoveParticleGroup(BubbleConfig::Splash::kParticleGroup);
}

void BubbleManager::Update(float deltaTime) {
	for(const auto&bubble:bubbles_){ 
		bubble->Update();

		if (indicator_ != nullptr && bubble->IsActive()) {
			indicator_->DrawCircle(bubble->GetPosition(), BubbleConfig::kExplosionRadius, BubbleConfig::kRangeColor);
		}
	}
	// 遅らせていた連鎖の演出を、時間が来たものから出す
	// - 出したものは、残り時間を 0 以下のままにしておき、下の erase_if でまとめて消す
	for (PendingEffect& effect : pendingEffects_) {
		effect.delay -= deltaTime;
		if (effect.delay <= 0.0f) {
			PlayBlastEffect(effect.center, effect.order);
		}
	}
	std::erase_if(pendingEffects_, [](const PendingEffect& effect) { return effect.delay <= 0.0f; });

	for (const auto&explosion:explosions_) {
		explosion->Update(deltaTime);
	}
}

void BubbleManager::Capture(Enemy* enemy) {
	//空いてる泡を一つ取り出して敵を閉じ込める。
	if (Bubble*bubble=bubbles_.FindInactive()) {
		bubble->Capture(enemy);
		GameSound::PlaySE(SoundId::SeCatch);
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

		// 演出
		// - 1つ目(針が当たった泡)は、すぐに出す
		// - 2つ目からは、起きた順に kInterval 秒ずつ遅らせる予定にして、Update で出す
		// - 例: 間隔 0.1 なら、2つ目は 0.1 秒後、3つ目は 0.2 秒後(「パン、パン、パァン」と続いて聞こえる)
		if (i == 0) {
			PlayBlastEffect(center, i);
		} else {
			const float delay = BubbleConfig::ChainEffect::kInterval * static_cast<float>(i);
			pendingEffects_.push_back({ center, delay, i });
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

void BubbleManager::PlayBlastEffect(const Vector3& center, size_t order) {
	// 広がる球(空きがなければ、球だけ省く)
	if (Explosion* explosion = explosions_.FindInactive()) {
		explosion->Start(center, BubbleConfig::kExplosionRadius);
	}
	// 水しぶき(割れた泡の位置から、上へ跳ねる。粒の上限を超えた分は、エンジンが出さない)
	ParticleManager::GetInstance()->Emit(BubbleConfig::Splash::kParticleGroup, center, BubbleConfig::Splash::kCount);

	// 割れた音。連鎖が進むほど高くする
	// - 高さ = 1 + 番号 × 上げ幅(上限まで)
	// - 例: 上げ幅 0.08 なら、1つ目 1.0、2つ目 1.08、3つ目 1.16 倍
	using namespace BubbleConfig::ChainEffect;
	const float pitch = (std::min)(1.0f + kPitchStep * static_cast<float>(order), kMaxPitch);
	GameSound::PlaySE(SoundId::SeBubblePop, 1.0f, pitch);
}

void BubbleManager::RemoveEmptyBubbles() {
	for (const auto& bubble : bubbles_) {
		if (bubble->IsActive() && !bubble->IsEnemyAlive()) {
			bubble->Burst(); // 中の敵は、もういないので、泡が消えるだけ
		}
	}
}
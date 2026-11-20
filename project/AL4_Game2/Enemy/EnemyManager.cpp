#include"EnemyManager.h"
#include"../GameConfig.h"
#include"../Util/GameUtil.h"
#include<cmath>
#include<numbers>


void EnemyManager::Initialize(ObjModel* enemyModel) {
	enemies_.Create(EnemyConfig::kPoolSize, enemyModel);
	spawnTimer_ = 0.0f; // 最初の1体は、すぐに出す
}

void EnemyManager::Update(float deltaTime, const Vector3& playerPosition) {
	UpdateSpawn(deltaTime, playerPosition);

	for (const auto& enemy : enemies_) {
		enemy->Update(deltaTime, playerPosition);
	}
}

void EnemyManager::UpdateSpawn(float deltaTime, const Vector3& playerPosition) {
	// 出現の間隔が来るまで、待つ
	GameUtil::CountDown(spawnTimer_, deltaTime);
	if (spawnTimer_ > 0.0f) {
		return;
	}
	spawnTimer_ = EnemyConfig::kSpawnInterval;

	// 同時に出る数の上限に達していたら、出さない
	if (enemies_.CountActive() >= EnemyConfig::kMaxAlive) {
		return;
	}

	//敵の生成
	Enemy* enemy = enemies_.FindInactive();
	if (enemy == nullptr) {
		return;
	}

	// プレイヤーを中心にした円の上の、ランダムな位置(画面の外)に出す
	const float angle = Random::Range(0.0f,2.0f*std::numbers::pi_v<float>);
	const Vector3 offSet = {std::cos(angle)*EnemyConfig::kSpawnDistance,0.0f,std::sin(angle)*EnemyConfig::kSpawnDistance};
	enemy->Spawn(playerPosition + offSet);

}

int EnemyManager::ApplyExplosion(const Vector3&center,float radius,float damage) {
	const Collision::Sphere explosionArea = GameUtil::MakeCollider(center, radius);
	int killCount = 0;
	for (const auto& enemy : enemies_) {
		if (!enemy->IsActive() || !IsCollision(explosionArea, enemy->GetCollider())) {
			continue;
		}

		if (enemy->TakeDamage(damage)) {
			++killCount;
		}
	}
	return killCount;
}
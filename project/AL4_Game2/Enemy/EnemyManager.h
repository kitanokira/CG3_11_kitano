#pragma once
#include <Engine.h>
#include "Enemy.h"
#include "../Util/ObjectPool.h"

// 通常敵(魚)を、まとめて管理する。
// 一定の間隔で敵を出す・全員を動かす・爆発のダメージを、範囲の中の敵に配る、がここの仕事。
class EnemyManager
{
public:
	//最初に一回だけ敵をまとめて作っておく
	void Initialize(ObjModel* enemyModel);

	//更新処理 
	void Update(float deltaTime, const Vector3& playerPosition);

	//爆発の範囲の中の敵に、ダメージを与える
	int ApplyExplosion(const Vector3& center, float radius, float damage);

	//敵の一覧
	ObjectPool<Enemy>& GetEnemies() {
		return enemies_;
	}

private:

	//出現の感覚が来たら、プレイヤーの周りのランダムな位置に敵を出す
	void UpdateSpawn(float deltaTime, const Vector3& playerPosition);

	ObjectPool<Enemy> enemies_;
	float spawnTimer_ = 0.0f;//次の敵を出すまでの残り時間
};



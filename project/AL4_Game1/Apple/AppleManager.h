#pragma once
#include "../GameStats.h"
#include "BaseApple.h"
#include <memory>
#include <random>
#include <vector>

class Player;

/// <summary>
/// リンゴの出現・更新・判定・削除をまとめて管理する
/// (落下パターンや、時間経過で難しくする処理は、あとでここに足す)
/// </summary>
class AppleManager {
public:
	/// <summary>
	/// 初期化　中でモデルをセットしたりしてる
	/// </summary>
	void Initialize();

	/// <summary>
	/// 出現 → 移動 → 判定 → 削除 の順に、毎フレーム処理する
	/// 判定は、全員が動いたあとに行う(プレイヤーは、呼ぶ前に更新しておくこと)
	/// </summary>
	void Update(float deltaTime, float difficulty,Player& player, GameStats& stats);

	/// <summary>
	/// デバッグ用に、全リンゴの当たり判定(球)の枠線を登録する
	/// </summary>
	void DebugDraw() const;

	size_t GetCount() const {
		return apples_.size();
	}

private:
	void SpawnGold(float difficulty);
	void Spawn(float difficulty, bool isFever);
	void CheckCollisions(Player& player, GameStats& stats);

private:
	ObjModel* appleModel_ = nullptr; // 借りているだけ
	ObjModel* rottenModel_ = nullptr;
	ObjModel* goldenModel_ = nullptr;
	std::vector<std::unique_ptr<BaseApple>> apples_;
	float spawnTimer_ = 0.0f;
	std::mt19937 random_{ std::random_device{}() };

	size_t nextGoldIndex_ = 0;
};

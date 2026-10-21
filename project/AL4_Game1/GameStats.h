#pragma once
#include"GameConfig.h"

// 1回のプレイの成績(リンゴが「取られた」「落ちた」ときに書き換え、リザルトで表示する)
// リンゴは、スコアの置き場所(GameScene)を知らなくてよい。渡されたこの構造体だけを書き換える
struct GameStats {
	int score = 0;       // スコア
	int combo = 0;       // 今のコンボ数
	int maxCombo = 0;    // 最大コンボ数(リザルト用)
	int caughtCount = 0; // 取ったリンゴの数(リザルト用)
	bool stunRequested = false;   // 硬直の依頼

	bool feverRequested = false;   // フィーバー開始の依頼
	bool isFever = false;          // フィーバー中か


	// コンボを +1 する(最大コンボも更新する)
	void AddCombo() {
		++combo;
		if (combo > maxCombo) {
			maxCombo = combo;
		}
	}

	// コンボ倍率を計算
	float GetComboMultiplier() const {
		float multiplier=1.0f + static_cast<float>(combo / GameConfig::kComboStep) * GameConfig::kComboBonus;
		if (isFever) {
			multiplier *= GameConfig::kFeverScoreRate;
		}
		return multiplier;
	}

	// コンボを切る
	void ResetCombo() {
		combo = 0;
	}


};

// 直前のプレイの成績の置き場(GameScene が書き込み、ResultScene が読む)
namespace GameResult {
	inline GameStats lastStats;
}

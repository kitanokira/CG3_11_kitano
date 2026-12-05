#pragma once

// ゲームの結果。GamePlayScene が決めて、ResultScene が読む
enum class GameResult {
	Clear,      // ボスを倒した
	GameOver,   // プレイヤーのHPが0になった
};

// シーンをまたいで、結果を渡すための置き場所
// (シーンは切り替えると壊れるので、シーンのメンバには残せない)
namespace ResultData {
	inline GameResult lastResult = GameResult::Clear;
}

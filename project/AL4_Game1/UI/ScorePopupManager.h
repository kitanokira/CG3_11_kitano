#pragma once
#include <Engine.h>
#include "../Timer/Timer.h"
#include "NumberDisplay.h"
#include <array>
#include <memory>

/// <summary>
/// リンゴを受けた場所に、増えた点(＋100 など)を出す
/// 上へ動かしながら、だんだん透明にして、消す
/// </summary>
class ScorePopupManager {
public:
	/// <summary>
	/// 準備する(同時に出せる数ぶんの表示を、あらかじめ作っておく)
	/// </summary>
	void Initialize(uint32_t numbersTexture, uint32_t plusTexture);

	/// <summary>
	/// 1つ出す。worldPosition は受けた場所(3D)。camera は 3D から画面の位置への変換に使う
	/// </summary>
	void Spawn(const Vector3& worldPosition, int score, const Camera& camera);

	void Update(float deltaTime);
	void Draw();

private:
	// 1つの飛び出し表示
	struct Popup {
		bool isActive = false;          // 使用中か(false なら、空き)
		Vector2 startPosition = {};     // 出た位置(画面の座標)
		Timer timer;                    // 出てからの時間
		NumberDisplay number;           // 点数の数字
		std::unique_ptr<Sprite> plus;   // 「＋」の記号
	};

	static constexpr int kMaxPopups = 16;          // 同時に出せる数(全部使用中なら、新しいものは出さない)

	// 動きの調整用
	static constexpr float kLifeTime = 0.8f;       // 出てから消えるまでの時間(秒)
	static constexpr float kRiseDistance = 70.0f;  // 上へ動く距離(ピクセル)
	static constexpr float kFadeStart = 0.4f;      // 寿命の何割から、透明になり始めるか
	static constexpr float kDigitSize = 40.0f;     // 数字の高さ(ピクセル)
	static constexpr float kPopEnd = 0.15f;        // 出た直後の「ぽん」と大きくなる動きが、寿命の何割で終わるか
	static constexpr float kPopScale = 0.5f;       // 出た瞬間に増える大きさ(0.5 = 1.5倍)
	static constexpr float kWorldOffsetY = 1.0f;   // 受けた位置より、どれだけ上に出すか(3Dの単位)

	std::array<Popup, kMaxPopups> popups_;
};

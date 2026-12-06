#pragma once
#include <Engine.h>
#include <array>
#include <memory>
#include "../GameConfig.h"

// タイトル画面の泡。下から上へ、1つずつ上がっていく。
// - 自分の仕事は、泡を動かすことだけ。シーンは Initialize / Update / Draw を呼ぶだけ
// - 泡は Initialize で全部作り、そのあとは作ったり壊したりしない(ObjectPool と同じ考え方)
// - 画面の上へ出た泡は、下へ戻し、大きさ・速さ・横の位置を選び直して、また上げる
class TitleBubbles {
public:
	/// <summary>
	/// 最初に1回だけ: 泡を全部作り、画面のあちこちに散らす
	/// </summary>
	/// <param name="texture">泡1個の画像</param>
	void Initialize(uint32_t texture);

	// 毎フレーム: 泡を上げ、左右にゆらし、上へ出た泡を下へ戻す
	void Update(float deltaTime);

	// 毎フレーム: 描く注文を出す(先に注文したものが下になるので、ロゴより先に呼ぶと、ロゴの後ろに出る)
	void Draw();

private:
	// 泡1つ分
	struct Bubble {
		std::unique_ptr<Sprite> sprite;
		float baseX = 0.0f;       // ゆれの真ん中の x
		float y = 0.0f;           // 今の y(画面の座標は下向きが + なので、上がるほど小さくなる)
		float size = 0.0f;        // 画面での大きさ(ピクセル。縦横同じ)
		float speed = 0.0f;       // 上がる速さ(1秒に何ピクセル)
		float swaySpeed = 0.0f;   // ゆれの速さ(1秒に進む角度)
		float swayAngle = 0.0f;   // ゆれの今の角度(sin に渡す)
	};

	// 泡の大きさ・速さ・濃さ・横の位置・ゆれを、選び直す(y は呼ぶ側で決める)
	void Respawn(Bubble& bubble);

	std::array<Bubble, TitleBubbleConfig::kCount> bubbles_;
};

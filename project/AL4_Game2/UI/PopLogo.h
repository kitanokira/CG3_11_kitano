#pragma once
#include <Engine.h>
#include <memory>

// 少し待ってから、弾んで出てくるロゴ(画像1枚)。
// - 動き: 待つ → 0 から少し大きく(約 1.1 倍)なって、1 倍に戻って止まる
// - 待つ時間・弾む時間・位置は Initialize で渡すので、クリアにもゲームオーバーにも使える
// - 自分の仕事は、大きさを変えることだけ。持ち主は Initialize / Update / Draw を呼ぶだけ
class PopLogo {
public:
	/// <summary>
	/// 最初に1回だけ: 画像を置き、大きさ 0(見えない)から始める
	/// </summary>
	/// <param name="texture">ロゴの画像</param>
	/// <param name="position">画面での位置(画像の真ん中)</param>
	/// <param name="delay">出るまで待つ秒</param>
	/// <param name="popTime">弾んで止まるまでの秒</param>
	void Initialize(uint32_t texture, const Vector2& position, float delay, float popTime);

	// 毎フレーム: 時間を進めて、大きさを決める
	void Update(float deltaTime);

	// 毎フレーム: 描く注文を出す
	void Draw();

	// 弾み終わって、止まったか
	bool IsFinished() const {
		return timer_ >= delay_ + popTime_;
	}

private:
	std::unique_ptr<Sprite> sprite_;
	Vector2 size_ = {};       // 止まったときの、画面での大きさ(画像の元の大きさ × 表示倍率)
	float delay_ = 0.0f;      // 出るまで待つ秒
	float popTime_ = 0.0f;    // 弾んで止まるまでの秒
	float timer_ = 0.0f;      // 経過秒(Initialize から)
};

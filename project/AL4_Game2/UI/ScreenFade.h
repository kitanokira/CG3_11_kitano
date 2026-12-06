#pragma once
#include <Engine.h>
#include <memory>

// 画面全体を、色の付いた板で覆って、だんだん暗くする・明るくする。
// - 色は Initialize で決める(ふつうは黒。白にすれば、光って切り替わる演出になる)
// - 変えるのは α(不透明さ)だけ
//   - フェードアウト: α が 0 → 1(だんだん覆われる)
//   - フェードイン:   α が 1 → 0(覆いが消えていく)
class ScreenFade
{
public:
	void Initialize(const Vector3& color = { 0.0f,0.0f,0.0f });

	// だんだん覆う(duration 秒で、透明 → 覆われた状態)
	void StartFadeOut(float duration);

	// だんだん明るくする(duration 秒で、覆われた状態 → 透明)
	void StartFadeIn(float duration);

	// 毎フレーム: 時間を進めて、α を決める
	// - 演出のスローの影響を受けないように、本当の経過時間を渡す
	void Update(float deltaTime);

	// 毎フレーム: 描く注文を出す。ほかの UI より後に呼ぶ(先に注文したものが下になるので、最後 = 一番上)
	void Draw();

	// 今のフェードが、最後まで進んだか(何もしていないときも true)
	bool IsFinished() const {
		return elapsed_ >= duration_;
	}

private:
	enum class State {
		None,      // 何もしていない
		FadeOut,   // 覆っていく途中、または覆い終わった
		FadeIn,    // 明るくしていく途中、または明るくなり終わった
	};

	// α を色に入れて、スプライトに渡す
	void ApplyAlpha();

	std::unique_ptr<Sprite> sprite_;   // 画面いっぱいの板
	Vector3 color_ = {};               // 板の色(α 以外)
	State state_ = State::None;
	float duration_ = 0.0f;            // 今のフェードにかける時間(秒)
	float elapsed_ = 0.0f;             // 始めてから経った時間(秒)
	float alpha_ = 0.0f;               // 今の不透明さ(0 = 透明、1 = 完全に覆う)

};
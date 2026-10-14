#pragma once

// 汎用タイマー(カウントダウン、制限時間、フィーバーの長さ、硬直などに使い回す)
class Timer {
public:
	// duration 秒のカウントを、最初から始める
	void Start(float duration);

	// 毎フレーム呼ぶ
	void Update(float deltaTime);

	// 時間が終わったか(Start を呼ぶ前は、duration_ が 0 なので、true になる)
	bool IsFinished() const;

	// 残り時間(秒)
	float GetRemaining() const;

	// 進み具合: 0.0(開始) → 1.0(終了)
	float GetProgress() const;

private:
	float duration_ = 0.0f;
	float elapsed_ = 0.0f;
};
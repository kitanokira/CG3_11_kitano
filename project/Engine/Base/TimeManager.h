#pragma once
#include <chrono>

// ゲーム全体の時間の流れを管理するクラス(static クラス)
//  ・FPS を60に固定する(VSync に加えて時間でも待つ)
//  ・deltaTime / timeScale を提供する(FPS がぶれても移動量が変わらないようにするため)
class TimeManager
{
public:
	// 基準時間を記録する(エンジンの初期化が終わった後に1回だけ呼ぶ)
	static void Initialize();

	// 1/60秒経つまで待ち、deltaTime を確定する(毎フレーム頭で1回だけ呼ぶ)
	static void Update();

	// ゲッター(外部から時間をもらうための関数)
	static float GetDeltaTime();         // timeScale を掛けた時間(ゲーム用)
	static float GetUnscaledDeltaTime(); // 生の時間(UI やメニュー画面用)
	static float GetTimeScale();         // 時間にかかるスケール倍率

	// セッター(スローモーションの ON/OFF 用)
	static void SetTimeScale(float scale);

private:
	// 外部から勝手にインスタンス化させない
	TimeManager() = delete;

	// FPS固定用の「理想の時刻」。待ちすぎた分を次のフレームで取り戻すため、実際の時刻とは別に持つ
	static std::chrono::steady_clock::time_point reference_;
	// 前回Updateが終わった実際の時刻(deltaTime計算用)
	static std::chrono::steady_clock::time_point lastTime_;
	// 生のフレーム間隔(秒)
	static float rawDeltaTime_;
	// 時間の倍率(1.0が通常、0.5がスロー)
	static float timeScale_;
};

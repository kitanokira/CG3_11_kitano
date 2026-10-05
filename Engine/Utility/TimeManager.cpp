#include "TimeManager.h"
#include <thread>

namespace {
	// 1/60秒ぴったりの時間(マイクロ秒)
	constexpr std::chrono::microseconds kMinTime{ 1000000 / 60 };
	// 1/60秒よりわずかに短い時間(60Hzちょい上くらいのモニターでは待たずにスルーするため)
	constexpr std::chrono::microseconds kMinCheckTime{ 1000000 / 65 };
	// deltaTime の上限(秒)。初回ロードやウィンドウ移動・ブレークポイントで止まったときに
	// OBJが瞬間移動しないようにする
	constexpr float kMaxDeltaTime = 0.1f;
}

// 静的メンバ変数の実体定義
std::chrono::steady_clock::time_point TimeManager::reference_;
std::chrono::steady_clock::time_point TimeManager::lastTime_;
float TimeManager::rawDeltaTime_ = 0.0f;
float TimeManager::timeScale_ = 1.0f;

void TimeManager::Initialize() {
	// 現在時間を記録する(steady_clock は未初期化時の値が未定義なので、代入して初期化しておく)
	reference_ = std::chrono::steady_clock::now();
	lastTime_ = reference_;
	// まだ測っていないので、1フレーム分(kMinTime)を仮の値にしておく(0除算の防止)
	rawDeltaTime_ = std::chrono::duration<float>(kMinTime).count();
}

void TimeManager::Update() {
	// 現在時間を取得する
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	// 前回記録からの経過時間を取得する
	std::chrono::microseconds elapsed =
		std::chrono::duration_cast<std::chrono::microseconds>(now - reference_);

	// 1/60秒(よりわずかに短い時間)経っていない場合
	if (elapsed < kMinCheckTime) {
		// 1/60秒経過するまで微小なスリープを繰り返す
		while (std::chrono::steady_clock::now() - reference_ < kMinTime) {
			// 1マイクロ秒スリープ
			std::this_thread::sleep_for(std::chrono::microseconds(1));
		}
	}

	// 待機が終わった後の実際の時間で deltaTime を確定する(待つ前の値だと1/60秒に足りないため)
	now = std::chrono::steady_clock::now();
	rawDeltaTime_ = std::chrono::duration<float>(now - lastTime_).count();
	if (rawDeltaTime_ > kMaxDeltaTime) {
		rawDeltaTime_ = kMaxDeltaTime;
	}
	lastTime_ = now;

	// 基準は now ではなく「理想の時刻」で1フレーム分進める。
	// sleep は約1ms刻みで待ちすぎるので、now を基準にすると誤差が毎フレーム積み上がり、
	// 60FPSにならない(約56FPS)。理想の時刻で進めれば、待ちすぎた分は次のフレームで短縮される。
	reference_ += kMinTime;
	// 1フレーム以上遅れていたら、追いつこうとして連続で待たずに走らないよう、現在時刻に合わせ直す
	if (now - reference_ > kMinTime) {
		reference_ = now;
	}
}

float TimeManager::GetDeltaTime() {
	// 生の時間にスケール(倍率)をかけて返す
	return rawDeltaTime_ * timeScale_;
}

float TimeManager::GetUnscaledDeltaTime() {
	// スローの影響を受けない生の時間を返す
	return rawDeltaTime_;
}

float TimeManager::GetTimeScale() {
	// 現在のスケール倍率を返す
	return timeScale_;
}

void TimeManager::SetTimeScale(float scale) {
	// マイナス時間は無効
	if (scale < 0.0f) {
		scale = 0.0f;
	}
	timeScale_ = scale;
}

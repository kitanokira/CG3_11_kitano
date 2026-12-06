#pragma once
#include "ScreenFade.h"
#include "../Scene/GameResult.h"

// クリア・ゲームオーバーのときの、終わりの演出の時間割を進める。
// - 自分では、ボスもカメラも動かさない。「今どうすればいいか」を答えるだけ(シーンが、それぞれの担当に渡す)
// - 最後のフェードアウトだけは、自分で持っている ScreenFade で行う
// - 時間割
//   - クリア: 揺れが強くなる → 爆発 → 揺れが収まる → フェードアウト → 終わり
//   - 負け:   スローで小舟を見る → フェードアウト → 終わり
class GameEndSequence {
public:
	// 最初に1回だけ: フェードの板を作る
	void Initialize();

	/// <summary>
	/// 演出を始める(勝ち負けが決まったフレームに、1回だけ呼ぶ)
	/// </summary>
	/// <param name="result">クリアか、ゲームオーバーか</param>
	/// <param name="cameraFrom">今、カメラが見ている点(ふつうはプレイヤーの位置)</param>
	/// <param name="cameraTo">カメラを寄せる先(クリア = ボス、負け = プレイヤー)</param>
	void Start(GameResult result, const Vector3& cameraFrom, const Vector3& cameraTo);

	// 毎フレーム: 時間割を進める(スローの影響を受けないように、本当の経過時間を渡す)
	void Update(float deltaTime);

	// 毎フレーム: フェードの描く注文を出す(ほかの UI より後に呼ぶ)
	void Draw();

	// 演出の途中か(Start してから、終わったあとも true)
	bool IsPlaying() const {
		return stage_ != Stage::None;
	}

	// 演出が最後まで終わったか(true になったら、シーンを切り替える)
	bool IsFinished() const {
		return stage_ == Stage::Finished;
	}

	// ボスが爆発するフレームか(そのフレームだけ true)
	bool IsExplodeTiming() const {
		return isExplodeTiming_;
	}

	// 物が動く速さの倍率(1 = いつもどおり、0.3 = スロー)。deltaTime に掛けて使う
	float GetTimeScale() const;

	// カメラの距離の倍率(1 = いつもどおり、0.5 = 半分の距離まで寄る)
	float GetZoomRate() const;

	// カメラが見る点(cameraFrom から cameraTo へ、寄るのと一緒に移っていく)
	Vector3 GetCameraTarget() const;

	// カメラの位置に足す、揺れのずれ(揺れていないときは 0)
	const Vector3& GetShakeOffset() const {
		return shakeOffset_;
	}

private:
	enum class Stage {
		None,             // 演出していない(ゲーム中)
		ClearShake,       // クリア: スローの中、揺れがだんだん強くなる
		ClearAfterglow,   // クリア: 爆発したあと、揺れが収まっていく
		GameOverSlow,     // 負け: スローで、小舟を見せる
		FadeOut,          // 暗くしている途中
		Finished,         // 暗くなりきった(シーンを切り替えてよい)
	};

	// 次の段階へ進む(段階の時間を 0 に戻す。FadeOut なら、フェードも始める)
	void ChangeStage(Stage next);

	// カメラの寄りの進み具合(0 = 寄っていない、1 = 寄りきった)
	float GetZoomProgress() const;

	ScreenFade fade_;

	Stage stage_ = Stage::None;
	float stageTimer_ = 0.0f;       // 今の段階に入ってから経った時間(段階を進める判定に使う)
	float totalTimer_ = 0.0f;       // 演出が始まってから経った時間(カメラの寄りに使う)
	Vector3 cameraFrom_ = {};       // カメラが見ていた点
	Vector3 cameraTo_ = {};         // カメラを寄せる先
	Vector3 shakeOffset_ = {};      // このフレームの揺れのずれ
	bool isExplodeTiming_ = false;  // このフレームで爆発するか
};
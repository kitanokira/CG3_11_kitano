#pragma once
#include <Engine.h>
#include <memory>
#include <vector>
#include "BossState/BossState.h"

class RangeIndicator;

// ボス(巨大なサメ)。倒すとゲームクリア。
// 泡弾では捕獲できない。泡の爆発に巻き込むことでだけ、ダメージを与えられる。
class Boss {
public:
	struct ShotRequest {
		Vector3 position;    // 出る位置
		Vector3 direction;   // 飛ぶ向き(長さ1)
	};

	/// <summary>
	/// 最初に1回だけ: モデルを設定する(出現するまでは、隠しておく)
	/// </summary>
	/// <param name="model">見た目のモデル(持ち主ではない)。サメのモデルができるまでは、魚を大きくして代用する</param>
	void Initialize(ObjModel* model,RangeIndicator* indicator);

	/// <summary>
	/// 出現させる(HPを満タンにして、指定の位置に表示する)
	/// </summary>
	void Appear(const Vector3& position);

	/// <summary>
	/// 今の状態の Update を呼ぶ
	/// </summary>
	void Update(float deltaTime, const Vector3& playerPosition);

	/// <summary>
	/// ダメージを受ける(HPが0になると、倒されて消える)。体が一瞬、白く光る
	/// </summary>
	void TakeDamage(float damage);

	// 爆発する(見えなくして、パーティクルと音を出す。終わりの演出から1回だけ呼ぶ)
	void Explode();

	// 攻撃をやめて、その場で止まる(ゲームオーバーの演出中に、攻撃や音が続かないように)
	// - 今の状態を捨て、体の色を戻し、鳴っている構え・突進の音も止める
	// - もう一度動かすときは、Appear で出し直す
	void StopActing();

	// 後片付け(爆発のパーティクルのグループを消す。シーンの Finalize で呼ぶ)
	void Finalize();

	// ── 状態クラス(BossState)から使う窓口 ──
	
	// 次の状態を予約する
	void ChangeState(std::unique_ptr<BossState> nextState);

	// 目標のほうを向いて、近づく(目標とほぼ同じ位置なら、何もしない)
	void MoveToward(const Vector3& target, float speed, float deltaTime);

	// 向いている方向へ、まっすぐ進む
	void MoveForward(float speed, float deltaTime);
	// 目標のほうを向く(動かない)
	void FaceToward(const Vector3& target);
	// 体の色を変える
	// - 光っている間は、光り終わってから、この色に戻る
	void SetColor(const Vector4& color);
	//の弾を撃ちたい、と頼む
	void RequestShot(const Vector3& position, const Vector3& direction);
	//攻撃が来る帯を表示するのをリクエスト
	void ShowWarningLine(const Vector3& start, const Vector3& direction, float length, float width);


	//GamePlayScene が使う(頼まれた弾を撃つ) ──
	const std::vector<ShotRequest>& GetShotRequests() const {
		return shotRequests_;
	}
	// 頼みごとを空にする(撃ち終わったら呼ぶ。中身を消すだけで、確保したメモリは残るので、次も作り直さない)
	void ClearShotRequests() {
		shotRequests_.clear();
	}

	// ── 状態を読む ──
	bool IsActive() const { return isActive_; }       // 出現していて、まだ倒されていないか
	bool IsDefeated() const { return isDefeated_; }   // 倒されたか(ゲームクリアの判定に使う)
	float GetHp() const { return hp_; }
	const Vector3& GetPosition() const {return object_.transform.translation_;}
	const Vector3& GetForward() const {return forward_;}
	const char* GetStateName() const;                 // 今の状態の名前(確認用)
	Collision::Sphere GetCollider() const;            // 当たり判定の球

private:
	// 予約された状態があれば、切り替える(今の状態の Exit → 次の状態の Enter)
	void ApplyNextState(const Vector3& playerPosition);

	// 今の体の色を、Material に入れる(光っている間は光る色、それ以外は baseColor_)
	void ApplyColor();

	Object3D object_;          // 見た目と位置
	Vector4 baseColor_ = {};   // 光っていないときの色(状態クラスが SetColor で決める。ふだんの色か、攻撃の構えの赤)
	float hitFlashTimer_ = 0.0f;   // 光っている残りの秒(0 = 光っていない)
	Vector3 forward_ = { 0.0f, 0.0f, 1.0f };   // 向いている方向(長さ1)
	float hp_ = 0.0f;
	bool isActive_ = false;
	bool isDefeated_ = false;

	std::unique_ptr<BossState> state_;       // 今の状態
	std::unique_ptr<BossState> nextState_;   // 予約された次の状態(なければ nullptr)

	std::vector<ShotRequest> shotRequests_;  //このフレームに、撃ちたいと頼まれた弾
	RangeIndicator* indicator_ = nullptr;
};

#pragma once
#include"AppleConfig.h"
#include"../GameConfig.h"
#include "../GameStats.h"
#include "../Timer/Timer.h" 
#include <Engine.h>
#include <memory>

/// <summary>
/// リンゴの基底クラス(全種類に共通の部分と、種類ごとに違う部分の約束)
/// 共通: 位置、落下、地面に着いたかの判定、当たり判定(球)
/// 種類ごと(子が書く): 取ったとき(OnCaught)、地面に落ちたとき(OnLanded)に起きること
/// </summary>
class BaseApple {
public:
	/// <param name="model">見た目のモデル(持ち主ではない)</param>
	/// <param name="startPosition">出現する位置</param>
	BaseApple(ObjModel* model, const Vector3& startPosition);

	// 基底クラスのポインタ経由でdeleteされるので、virtualにしておく
	virtual ~BaseApple() = default;

	/// <summary>
	/// 毎フレームの更新(既定: まっすぐ下に落ちる。動きを変えたい子は、これを書き換える)
	/// </summary>
	virtual void Update(float deltaTime);

	/// <summary>
	/// カゴで受けたときに起きること(スコア、コンボなど)
	/// </summary>
	virtual void OnCaught(GameStats& stats) = 0;

	/// <summary>
	/// 地面に落ちたときに起きること(コンボが切れるかどうかなど)
	/// </summary>
	virtual void OnLanded(GameStats& stats) = 0;

	/// <summary>
	/// 地面に着いたか(リンゴの下端が、地面の高さ以下)
	/// </summary>
	bool HasLanded() const;

	/// <summary>
	/// 当たり判定用の球(今の位置から、その場で作る)
	/// </summary>
	Collision::Sphere GetSphere() const;

	void Bounce(const Vector3& fromPosition);   // fromPosition: 当たった相手の位置
	bool  IsAirborne() const {                       // 地面に落ちる判定をしてよいか
		return phase_ == Phase::kFall || phase_ == Phase::kBounce;
	}

	/// 消す印をつける(Managerが、あとでまとめて消す)
	void Kill() {
		isDead_ = true;
	}

	// 落下の速さを決める(AppleManager が、出すときの難易度に合わせて呼ぶ)
	void SetFallSpeed(float speed) {
		fallSpeed_ = speed;
	}

	bool IsDead() const {
		return isDead_;
	}

	// 落ちている最中か(カゴで受けられるのは、落ちている間だけ)
	bool IsFalling() const {
		return phase_ == Phase::kFall;
	}

protected:
	std::unique_ptr<Object3D> object_;                // 見た目と位置(作ると自動で描かれ、消えると自動で外れる)
	float fallSpeed_ = AppleConfig::kFallSpeedStart; // 落下の速さ
	float radius_ = AppleConfig::kRadius;         // 当たり判定の半径
	bool isDead_ = false;
	Vector3 velocity_ = {};                               // 弾かれたときの速度


	enum class Phase {
		kGrow,  // 大きくなる(scale 0 → 1)
		kShake, // 揺れる(落下の予告)
		kBounce,
		kFall,  // 落ちる
	};
	Phase phase_ = Phase::kGrow;
	Timer phaseTimer_;       // 今のフェーズの残り時間
	float baseScale_ = 0.0f; // 完成したときの大きさ(拡大率)

private:
	void ChangePhase(Phase next);

};

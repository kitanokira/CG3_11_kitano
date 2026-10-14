#pragma once
#include "../GameConfig.h"
#include "../GameStats.h"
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

	/// <summary>
	/// 消す印をつける(Managerが、あとでまとめて消す)
	/// </summary>
	void Kill() {
		isDead_ = true;
	}

	bool IsDead() const {
		return isDead_;
	}

protected:
	std::unique_ptr<Object3D> object_;                // 見た目と位置(作ると自動で描かれ、消えると自動で外れる)
	float fallSpeed_ = GameConfig::kAppleFallSpeed;   // 落下の速さ
	float radius_ = GameConfig::kAppleRadius;         // 当たり判定の半径
	bool isDead_ = false;
};

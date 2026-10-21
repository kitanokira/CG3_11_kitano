#pragma once
#include<Engine.h>
#include "../Timer/Timer.h"

class Player {
public:
	void Initialize(ObjModel* bodyModel, ObjModel* basketModel);
	void Update();

	Vector3 GetPosition() const;
	int GetFacing() const {
		return facing_;
	}

	//当たり判定を作成して渡す
	Collision::AABB GetPlayerAABB() const;   
	Collision::AABB GetBasketAABB() const;

	// 硬直させる(duration 秒の間、動けなくなる)
	void Stun(float duration);
	bool IsStunned() const {
		return !stunTimer_.IsFinished();
	}
private:
	//移動
	void Move();
	//旋回制御
	void UpdateTurn();

private:
	std::unique_ptr<Object3D> body_;     // 先に宣言(親)
	std::unique_ptr<Object3D> basket_;   // 体の子
	int facing_ = 1;                     // 右 = +1、左 = -1

	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;

	static constexpr float kTimeTurn = 0.2f;        // 旋回にかかる時間(秒)
	static constexpr float kPlayerSpeed_ = 6.0f;
	static constexpr float kBasketOffset = 1.2f;

	//当たり判定
	static constexpr Vector3 kBodyHalfSize_ = { 0.5f, 1.0f, 0.5f };
	static constexpr Vector3 kBasketHalfSize_ = { 0.4f, 0.3f, 0.5f };

	Timer stunTimer_;   // 硬直の残り時間(Start 前は長さ 0 なので、硬直していない扱い)
};
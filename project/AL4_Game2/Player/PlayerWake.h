#pragma once
#include<Engine.h>

class PlayerWake
{
public:
	void Initialize();

	void Update(float deltaTime, const Vector3& position, const Vector3& forward, float speed);

	void Finalize();     // グループを消す
private:
	float emitTimer_ = 0.0f;   // 前に出してからの経過時間
};

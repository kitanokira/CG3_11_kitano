#pragma once
#include"BaseApple.h"

class GoldenApple : public BaseApple
{
public:
	GoldenApple(ObjModel* model, const Vector3& startPosition);

	void Update(float deltaTime) override;
	void OnCaught(GameStats& stats) override;
	void OnLanded(GameStats& stats) override;

private:
	// ・キラキラを出す間隔の計測
	static constexpr float kSparkleInterval = 0.05f;   //間隔(秒)
	float sparkleTimer_ = 0.0f;
};
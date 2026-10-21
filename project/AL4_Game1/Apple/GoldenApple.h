#pragma once
#include"BaseApple.h"

class GoldenApple : public BaseApple
{
public:
	GoldenApple(ObjModel* model, const Vector3& startPosition);

	void OnCaught(GameStats& stats) override;
	void OnLanded(GameStats& stats) override;
};
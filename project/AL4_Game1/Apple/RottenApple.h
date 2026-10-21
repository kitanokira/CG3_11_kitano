#pragma once
#include "BaseApple.h"

/// <summary>
/// 腐ったのリンゴ
/// 取ると: スコア減算 + コンボが切れる
/// 地面に落ちると: 特にない　無視するのが良い
/// </summary>
class RottenApple : public BaseApple {
public:
	RottenApple(ObjModel* model, const Vector3& startPosition);

	void OnCaught(GameStats& stats) override;
	void OnLanded(GameStats& stats) override;
	bool CanBeStomped() const override {
		return true;   // 腐ったリンゴだけが、踏める
	}
};

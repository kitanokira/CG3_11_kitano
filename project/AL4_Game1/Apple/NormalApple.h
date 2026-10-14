#pragma once
#include "BaseApple.h"

/// <summary>
/// 通常のリンゴ(赤)
/// 取ると: スコア加算 + コンボ+1
/// 地面に落ちると: コンボが切れる
/// </summary>
class NormalApple : public BaseApple {
public:
	NormalApple(ObjModel* model, const Vector3& startPosition);

	void OnCaught(GameStats& stats) override;
	void OnLanded(GameStats& stats) override;
};

#pragma once
#include<Engine.h>

class GameEffects
{
public:
	static void Initialize();

	/// <summary>
	/// ダッシュ中のホコリ(足元で、毎回呼ぶ)
	/// </summary>
	static void SpawnDust(const Vector3& footPosition);

	/// <summary>
	/// 金のリンゴが落ちている間の、キラキラ(落ちているリンゴの位置で、一定の間隔ごとに呼ぶ)
	/// </summary>
	static void SpawnGoldTrail(const Vector3& applePosition);

private:

};


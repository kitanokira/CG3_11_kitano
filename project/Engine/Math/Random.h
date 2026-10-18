#pragma once
#include "Math/Vector.h"
#include <cstdint>
#include <random>

/// <summary>
/// 乱数を、どこからでも1行で使えるようにする静的クラス(TimeManagerと同じ形)
/// エンジン(乱数の元)は中に1つだけ持ち、全員で共有する
/// ※単一スレッド前提。マルチスレッドにするときは、engine_をthread_localにすること
/// </summary>
class Random {
public:
	/// <summary>種を、毎回違う値で決める(Engine::Initializeで1回だけ呼ぶ)</summary>
	static void Initialize();

	/// <summary>種を固定する。同じ乱数の並びを再現したいとき・デバッグ用</summary>
	static void SetSeed(uint32_t seed);

	/// <summary>min以上max未満のfloatを返す(minとmaxが逆でも動く)</summary>
	static float Range(float min, float max);

	/// <summary>min以上max以下のintを返す(両端を含む。サイコロなら RangeInt(1, 6))</summary>
	static int RangeInt(int min, int max);

	/// <summary>x, y, z を、それぞれ別々にmin〜maxの範囲でランダムにしたVector3を返す</summary>
	static Vector3 RangeVector3(const Vector3& min, const Vector3& max);

private:
	// 外部から勝手にインスタンス化させない
	Random() = delete;

	// 乱数エンジン(全員で共有する)
	static std::mt19937 engine_;
};
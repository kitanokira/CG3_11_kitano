#pragma once
#include "Math/Vector.h"

// 当たり判定に使う「形」
// エンジンには、描画用の class Sphere がすでにあるので、名前がぶつからないように namespace に入れる
// 使うときは Collision::Sphere のように書く(判定関数は、引数の型から見つかるので、Collision:: を書かなくてよい)
namespace Collision {

/// <summary>
/// 球
/// </summary>
struct Sphere {
	Vector3 center; // 中心
	float radius;   // 半径
};

/// <summary>
/// AABB(軸に平行な箱。回転できない)
/// </summary>
struct AABB {
	Vector3 min; // 最小の角
	Vector3 max; // 最大の角
};

/// <summary>
/// OBB(回転できる箱)
/// </summary>
struct OBB {
	Vector3 center;          // 中心
	Vector3 orientations[3]; // 箱の3本の軸(向き)。長さ1で、お互いに直角であること
	Vector3 size;            // 各軸方向の「半分の長さ」(中心から面までの距離)
};

} // namespace Collision

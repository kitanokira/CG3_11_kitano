#pragma once
#include "Collision/CollisionShapes.h"
#include "Math/Matrix/Matrix4x4.h"
#include <cstdint>

namespace Collision {

// ── 形を作る補助 ──

/// <summary>
/// AABBを、OBB(回転なしの箱)に変換する
/// </summary>
OBB ToOBB(const AABB& aabb);

/// <summary>
/// ワールド行列から、OBBを作る(Object3Dの位置・回転・拡大、親子関係が、そのまま反映される)
/// 使い方: MakeOBB(object.transform.CalcWorldMatrix(), {0, 0, 0}, {1, 1, 1})
/// </summary>
/// <param name="world">箱を付けるObject3Dのワールド行列</param>
/// <param name="localCenter">箱の中心。Object3Dの原点からのずれ(ローカル座標)</param>
/// <param name="halfSize">箱の半分の長さ(拡大する前の大きさ)。拡大は、ワールド行列から自動で掛かる</param>
OBB MakeOBB(const Matrix4x4& world, const Vector3& localCenter, const Vector3& halfSize);

// ── 当たり判定(当たっていればtrue。ぴったり接しているときも、当たりとする) ──
// 引数の順番は、どちらでもよい(IsCollision(球, 箱) と IsCollision(箱, 球) は同じ結果)

bool IsCollision(const Sphere& a, const Sphere& b);
bool IsCollision(const AABB& a, const AABB& b);
bool IsCollision(const OBB& a, const OBB& b);

bool IsCollision(const AABB& aabb, const Sphere& sphere);
bool IsCollision(const OBB& obb, const Sphere& sphere);
bool IsCollision(const AABB& aabb, const OBB& obb);
// AABBの中に、点が入っているか(ぴったり境界上も、入っているとする)
bool IsCollision(const AABB& aabb, const Vector3& point);


inline bool IsCollision(const Sphere& sphere, const AABB& aabb) {
	return IsCollision(aabb, sphere);
}
inline bool IsCollision(const Sphere& sphere, const OBB& obb) {
	return IsCollision(obb, sphere);
}
inline bool IsCollision(const OBB& obb, const AABB& aabb) {
	return IsCollision(aabb, obb);
}
inline bool IsCollision(const Vector3& point, const AABB& aabb) {
	return IsCollision(aabb, point);
}

// ── 目で確かめる用(デバッグ線) ──
// LineDrawerに線を登録する。実際に描かれるのは、EndFrameのとき。毎フレーム呼ぶこと
// colorCodeは、LineDrawer::AddLineと同じ形式

void DrawDebug(const Sphere& sphere, uint32_t colorCode);
void DrawDebug(const AABB& aabb, uint32_t colorCode);
void DrawDebug(const OBB& obb, uint32_t colorCode);

} // namespace Collision

#include "Collision.h"
#include "Math/Transform.h"
#include <algorithm>
#include <cmath>

namespace Collision {

	namespace {

		// 軸(axis)に、箱の影を落としたときの「影の半分の長さ」
		float ProjectOBB(const OBB& obb, const Vector3& axis) {
			return obb.size.x * std::fabs(Dot(obb.orientations[0], axis)) +
				obb.size.y * std::fabs(Dot(obb.orientations[1], axis)) +
				obb.size.z * std::fabs(Dot(obb.orientations[2], axis));
		}

		// 軸(axis)の上で、2つの箱が離れている(影が重ならない)ならtrue
		bool IsSeparatedOnAxis(const OBB& a, const OBB& b, const Vector3& axis) {
			// 平行な2本の軸の外積は、ほぼ0の長さになる。そのときは、調べても意味がないので、離れていないとする
			if (LengthSquared(axis) < 1e-12f) {
				return false;
			}
			const Vector3 unitAxis = Normalize(axis);

			// 中心どうしの距離(軸方向)が、2つの影の半分の長さの和より大きければ、隙間がある
			const float distance = std::fabs(Dot(b.center - a.center, unitAxis));
			return distance > ProjectOBB(a, unitAxis) + ProjectOBB(b, unitAxis);
		}

	} // namespace


OBB ToOBB(const AABB& aabb) {
	OBB obb;
	obb.center = (aabb.min + aabb.max) * 0.5f;
	// 回転なし = 軸は、ワールドのX・Y・Z軸のまま
	obb.orientations[0] = { 1.0f, 0.0f, 0.0f };
	obb.orientations[1] = { 0.0f, 1.0f, 0.0f };
	obb.orientations[2] = { 0.0f, 0.0f, 1.0f };
	obb.size = (aabb.max - aabb.min) * 0.5f;
	return obb;
}

OBB MakeOBB(const Matrix4x4& world, const Vector3& localCenter, const Vector3& halfSize) {
	// 行列の1〜3行目は、「ローカルのX・Y・Z軸が、ワールドでどちらを向いていて、どれだけ伸びているか」を表す
	// 長さ = 拡大率、長さを1にした向き = 箱の軸
	const Vector3 unitAxes[3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	float scales[3];

	OBB obb;
	for (int i = 0; i < 3; ++i) {
		const Vector3 row = { world.m[i][0], world.m[i][1], world.m[i][2] };
		scales[i] = Length(row);
		// 拡大率が0に近いと割れないので、そのときは、ワールドの軸で代用する
		obb.orientations[i] = (scales[i] > 1e-6f) ? row * (1.0f / scales[i]) : unitAxes[i];
	}

	obb.center = VectorTransform(localCenter, world);
	obb.size = { halfSize.x * scales[0], halfSize.y * scales[1], halfSize.z * scales[2] };
	return obb;
}

bool IsCollision(const Sphere& a, const Sphere& b) {
	// 中心どうしの距離が、半径の和以下なら当たり(平方根を避けるため、2乗で比べる)
	const float radiusSum = a.radius + b.radius;
	return LengthSquared(b.center - a.center) <= radiusSum * radiusSum;
}

bool IsCollision(const AABB& a, const AABB& b) {
	// X・Y・Zの3軸すべてで、範囲が重なっていれば当たり
	return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
		(a.min.y <= b.max.y && a.max.y >= b.min.y) &&
		(a.min.z <= b.max.z && a.max.z >= b.min.z);
}

bool IsCollision(const AABB& aabb, const Sphere& sphere) {
	// 球の中心から、箱でいちばん近い点までの距離で判定する
	// 各軸で、中心の座標を箱の範囲に押し込む(clamp)と、いちばん近い点になる
	const float dx = sphere.center.x - std::clamp(sphere.center.x, aabb.min.x, aabb.max.x);
	const float dy = sphere.center.y - std::clamp(sphere.center.y, aabb.min.y, aabb.max.y);
	const float dz = sphere.center.z - std::clamp(sphere.center.z, aabb.min.z, aabb.max.z);
	return dx * dx + dy * dy + dz * dz <= sphere.radius * sphere.radius;
}

bool IsCollision(const OBB& obb, const Sphere& sphere) {
	// 球の中心を、箱の「軸」を基準にした座標に直すと、箱はAABB(回転なし)と同じ扱いになる
	// 軸に内積を取ると、その軸方向での、中心からの距離が出る
	const Vector3 toSphere = sphere.center - obb.center;
	const float half[3] = { obb.size.x, obb.size.y, obb.size.z };

	float distanceSquared = 0.0f;
	for (int i = 0; i < 3; ++i) {
		const float p = Dot(toSphere, obb.orientations[i]);
		const float d = p - std::clamp(p, -half[i], half[i]); // 箱の外にはみ出した分
		distanceSquared += d * d;
	}
	return distanceSquared <= sphere.radius * sphere.radius;
}

bool IsCollision(const OBB& a, const OBB& b) {
	// 分離軸判定: どれか1本でも「隙間のある軸」があれば、当たっていない
	// 調べる軸は、面の向き(各箱の3本ずつ = 6本)と、辺どうしの外積(3 x 3 = 9本)

	for (int i = 0; i < 3; ++i) {
		if (IsSeparatedOnAxis(a, b, a.orientations[i]) || IsSeparatedOnAxis(a, b, b.orientations[i])) {
			return false;
		}
	}

	for (int i = 0; i < 3; ++i) {
		for (int j = 0; j < 3; ++j) {
			if (IsSeparatedOnAxis(a, b, Cross(a.orientations[i], b.orientations[j]))) {
				return false;
			}
		}
	}

	return true; // 隙間のある軸が1本もなかった
}

bool IsCollision(const AABB& aabb, const OBB& obb) {
	// AABBは、回転なしのOBBなので、OBBどうしの判定に任せる
	return IsCollision(ToOBB(aabb), obb);
}

bool IsCollision(const AABB& aabb, const Vector3& point) {
	// X・Y・Zの3軸すべてで、点が範囲の内側なら当たり
	return (point.x >= aabb.min.x && point.x <= aabb.max.x) &&
		(point.y >= aabb.min.y && point.y <= aabb.max.y) &&
		(point.z >= aabb.min.z && point.z <= aabb.max.z);
}


} // namespace Collision

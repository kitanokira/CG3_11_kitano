#include "Collision.h"
#include "3D/Primitive/LineDrawer.h"
#include <numbers>

namespace Collision {

void DrawDebug(const Sphere& sphere, uint32_t colorCode) {
	LineDrawer* lineDrawer = LineDrawer::GetInstance();

	// 球は、3つの輪(XY面・YZ面・ZX面)を描いて表す
	constexpr int kSegments = 24;
	constexpr float kStep = 2.0f * std::numbers::pi_v<float> / kSegments;

	for (int i = 0; i < kSegments; ++i) {
		const float c0 = std::cos(kStep * i) * sphere.radius;
		const float s0 = std::sin(kStep * i) * sphere.radius;
		const float c1 = std::cos(kStep * (i + 1)) * sphere.radius;
		const float s1 = std::sin(kStep * (i + 1)) * sphere.radius;
		const Vector3& o = sphere.center;

		lineDrawer->AddLine(o + Vector3{ c0, s0, 0.0f }, o + Vector3{ c1, s1, 0.0f }, colorCode); // XY面
		lineDrawer->AddLine(o + Vector3{ 0.0f, c0, s0 }, o + Vector3{ 0.0f, c1, s1 }, colorCode); // YZ面
		lineDrawer->AddLine(o + Vector3{ s0, 0.0f, c0 }, o + Vector3{ s1, 0.0f, c1 }, colorCode); // ZX面
	}
}

void DrawDebug(const AABB& aabb, uint32_t colorCode) {
	DrawDebug(ToOBB(aabb), colorCode); // 回転なしのOBBとして描く
}

void DrawDebug(const OBB& obb, uint32_t colorCode) {
	LineDrawer* lineDrawer = LineDrawer::GetInstance();

	// 8つの角を作る。番号を2進数で見ると、下から1桁目 = X、2桁目 = Y、3桁目 = Zの、+側か−側かになる
	Vector3 corners[8];
	for (int i = 0; i < 8; ++i) {
		const float sx = (i & 1) ? 1.0f : -1.0f;
		const float sy = (i & 2) ? 1.0f : -1.0f;
		const float sz = (i & 4) ? 1.0f : -1.0f;
		corners[i] = obb.center +
			obb.orientations[0] * (obb.size.x * sx) +
			obb.orientations[1] * (obb.size.y * sy) +
			obb.orientations[2] * (obb.size.z * sz);
	}

	// 辺は、番号が「ちょうど1桁だけ違う」角どうしを結んだ12本
	for (int i = 0; i < 8; ++i) {
		for (int bit = 1; bit <= 4; bit <<= 1) {
			if ((i & bit) == 0) {
				lineDrawer->AddLine(corners[i], corners[i | bit], colorCode);
			}
		}
	}
}

} // namespace Collision

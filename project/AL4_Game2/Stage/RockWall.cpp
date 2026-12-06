#include "RockWall.h"
#include "../GameConfig.h"
#include <cmath>
#include <numbers>

void RockWall::Initialize(ObjModel* rockModel) {
	// 岩を並べる線(四角)の、中心から辺までの距離
	// - 動ける範囲の端(50)から、少し外(+3 = 53)に並べる。範囲の端にいる船と、岩が重ならないように
	const float edge = FieldConfig::kHalfSize + RockConfig::kOffset;

	// 1辺に置く数
	// - 辺の長さ ÷ 間隔(例: 106 ÷ 4 = 26.5 → 切り上げて 27 個)
	// - 切り上げなので、実際の間隔は kSpacing より少し狭くなる(すき間が空かない向き)
	const float sideLength = edge * 2.0f;
	const int countPerSide = static_cast<int>(std::ceil(sideLength / RockConfig::kSpacing));
	const float step = sideLength / static_cast<float>(countPerSide);   // 実際の間隔(例: 106 ÷ 27 ≒ 3.9)

	rocks_.reserve(static_cast<size_t>(countPerSide) * 4);

	// 4辺を、角から角へ、ぐるっと1周するように置く
	// - along: 辺に沿った位置(-edge から始めて、+edge の手前まで。+edge は次の辺の始まりの角なので、置かない)
	// - out:   辺の位置(edge)に、外向き・内向きのずれを足したもの(一直線に並ぶと、人工的に見えるので)
	for (int side = 0; side < 4; side++) {
		for (int i = 0; i < countPerSide; i++) {
			const float along = -edge + step * static_cast<float>(i);
			const float out = edge + Random::Range(-RockConfig::kOffsetJitter, RockConfig::kOffsetJitter);

			// 辺ごとに、along と out を x, z に割り当てる(どの辺も、左回りに角から始まる)
			// - 0: 奥の辺   (+Z) 左の角 (-edge, +edge) から右へ
			// - 1: 右の辺   (+X) 奥の角 (+edge, +edge) から手前へ
			// - 2: 手前の辺 (-Z) 右の角 (+edge, -edge) から左へ
			// - 3: 左の辺   (-X) 手前の角 (-edge, -edge) から奥へ
			switch (side) {
			case 0: PlaceRock(rockModel, along, out); break;
			case 1: PlaceRock(rockModel, out, -along); break;
			case 2: PlaceRock(rockModel, -along, -out); break;
			case 3: PlaceRock(rockModel, -out, along); break;
			}
		}
	}
}

void RockWall::PlaceRock(ObjModel* rockModel, float x, float z) {
	auto rock = std::make_unique<Object3D>(rockModel);

	// 大きさ: 全体の大きさ(kMinScale ～ kMaxScale)に、縦だけ少しばらつきを付ける(背の高い岩・低い岩)
	// - 例: 大きさ 2.4、縦の倍率 1.2 → 拡大率 (2.4, 2.88, 2.4)
	const float scale = Random::Range(RockConfig::kMinScale, RockConfig::kMaxScale);
	const float heightRate = Random::Range(RockConfig::kMinHeightRate, RockConfig::kMaxHeightRate);
	rock->transform.scale_ = { scale, scale * heightRate, scale };

	// 向き: Y 軸でランダムに回す(同じモデルでも、向きが違えば、別の岩に見える)
	rock->transform.rotation_.y = Random::Range(0.0f, 2.0f * std::numbers::pi_v<float>);

	// 位置: モデルの y = 0 が水面の高さなので、y は 0 のまま
	rock->transform.translation_ = { x, 0.0f, z };

	rocks_.push_back(std::move(rock));
}

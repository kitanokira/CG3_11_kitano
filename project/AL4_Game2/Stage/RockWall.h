#pragma once
#include <Engine.h>
#include <memory>
#include <vector>

// プレイヤーが動ける範囲(FieldConfig::kHalfSize)の外側に、岩をぐるっと並べる。
// - 見た目だけ。当たり判定はない(プレイヤーが外へ出ないのは、Player の clamp のおかげ)
// - 岩は Initialize で全部作り、あとは動かさない
// - Object3D は、作るだけでエンジンが毎フレーム描いてくれる(Draw を呼ぶ必要はない)
class RockWall {
public:
	/// <summary>
	/// 最初に1回だけ: 四角い範囲の4辺に沿って、岩を並べる
	/// </summary>
	/// <param name="rockModel">岩のモデル(全部の岩で共有する)</param>
	void Initialize(ObjModel* rockModel);

private:
	// 岩を1つ置く(大きさと向きは、ランダムに少しずつ変える)
	void PlaceRock(ObjModel* rockModel, float x, float z);

	// Object3D はコピーも移動もできないので、unique_ptr で持つ(vector が大きくなっても、岩そのものは動かない)
	std::vector<std::unique_ptr<Object3D>> rocks_;
};

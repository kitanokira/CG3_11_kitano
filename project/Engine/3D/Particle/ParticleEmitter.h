#pragma once
#include "Math/Transform.h"
#include <cstdint>
#include <string>


/// <summary>
/// パーティクルの発生装置。決まった間隔で、指定したグループに粒を発生させる
/// 粒そのものは持たない(粒の持ち主は、ParticleManagerのグループ)
/// </summary>
class ParticleEmitter
{
public:
	/// <param name="name">粒を入れるパーティクルグループの名前(CreateParticleGroupで作ったもの)</param>
	ParticleEmitter(const std::string& name, const Transform& transform, uint32_t count, float frequency);

	/// <summary>
	/// 時間を進めて、頻度を超えたら発生させる(毎フレーム呼ぶ)
	/// </summary>
	void Update(float deltaTime);

	/// <summary>
	/// 今すぐ、設定どおりに発生させる
	/// </summary>
	void Emit();

	// ImGuiなどから調整できるように公開
	Transform transform;     // 発生装置の位置(今は、translateだけ使う)
	uint32_t count;          // 1回に発生させる数
	float frequency;         // 発生させる間隔(秒)

private:
	std::string name_;           // 粒を入れるグループ名
	float frequencyTime_ = 0.0f; // 前回の発生からの経過時間(秒)
};
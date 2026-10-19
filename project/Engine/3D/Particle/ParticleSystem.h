#pragma once
#include "Base/ComPtr.h"
#include "Math/DirectStruct.h"   // VertexData, Matrix4x4, Vector4
#include "Math/Transform.h"   // Transform(scale / rotate / translate)
#include "Collision/CollisionShapes.h"
#include <d3d12.h>
#include <cstdint>
#include <list>

class Camera;

/// <summary>
/// 板ポリを大量に描く(インスタンシング)クラス。
/// 粒の行列・色は StructuredBuffer(SRV)に並べてGPUへ渡し、1回のDrawInstancedで全部描く
/// </summary>

class ParticleSystem
{
public:
	// 粒を発生させる装置
	struct Emitter {
		Transform transform{ { 1.0f, 1.0f, 1.0f },{ 0.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 0.0f } };  // 発生装置の位置(今は、translateだけ使う)
		uint32_t count = 3;           // 1回に発生させる数
		float frequency = 0.5f;       // 発生させる間隔(秒)
		float frequencyTime = 0.0f;   // 前回の発生からの経過時間(秒)
	};

	// 範囲内の粒に、一定の加速度を与える場(風や重力など)
	struct AccelerationField {
		Vector3 acceleration{ 15.0f, 0.0f, 0.0f };                                   // 加速度(m/s^2)。初期値は+X方向に15
		Collision::AABB area{ { -1.0f, -1.0f, -1.0f },{ 1.0f, 1.0f, 1.0f } };       // 効果範囲(原点を中心に-1〜1)
	};

	// 1回で描ける最大数(バッファの大きさ)。足りなければ増やすだけでよい
	static constexpr uint32_t kMaxInstance = 1024;

	/// 板ポリの頂点バッファ、粒の配列バッファ、SRVを作る(Engine::Initializeのあとに1回呼ぶ)
	void Initialize();


	/// 粒を動かして、生きている粒だけをGPU用バッファに詰める(毎フレーム、Drawより前に呼ぶ)
	void Update(float deltaTime,const Camera& camera);

	/// 粒を描く(カメラは、Updateで更新済みのもの)
	/// <param name="textureHandle">テクスチャ。-1なら白1x1</param>
	void Draw(const Camera& camera, int textureHandle = -1);

	// trueなら、板が常にカメラのほうを向く(ビルボード)
	bool useBillboard_ = true;

	// 粒の発生装置
	Emitter emitter_;

	AccelerationField accelerationField_;
	bool useField_ = false;

	/// 今すぐ、emitter_の設定どおりに粒を発生させる
	void EmitNow();

private:
	// CPU側で粒の「挙動」を管理するためのデータ(GPUには渡さない)
	// ParticleForGPU(描画に必要なデータ)とは、別のものとして分けておく
	struct Particle {
		Transform transform;   // 位置・回転・拡大
		Vector3 velocity;      // 速度(m/s)
		Vector4 color;         // 色(aは寿命で上書きする)
		float lifeTime;        // 生きていられる時間(秒)
		float currentTime;     // 生まれてからの経過時間(秒)
	};

	// GPUに渡す、粒1個ぶんのデータ。Particle.VS.hlslのParticleForGPUと同じ並び
	struct ParticleForGPU {
		Matrix4x4 world;
		Vector4 color;
	};

	static_assert(sizeof(ParticleForGPU) == 80, "Particle.VS.hlslのParticleForGPUと大きさが違う");


	// 粒を1つ作る(translateは、発生場所の基準位置。そこからランダムにずらす)
	static Particle MakeNewParticle(const Vector3& translate);

	// emitterの設定どおりに、粒をcount個作って返す
	static std::list<Particle> Emit(const Emitter& emitter);

	// 生きている粒(増えたり減ったりするので、listで管理する)
	std::list<Particle> particles_;
	uint32_t numInstance_ = 0;   // 今フレーム描く数(上限は、バッファの大きさであるkMaxInstance)

	// 板ポリ(6頂点)
	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// 粒の配列(Upload Heap。Mapしたまま持ち続ける)
	ComPtr<ID3D12Resource> instancingResource_;
	ParticleForGPU* instancingData_ = nullptr;

	// 粒の配列を指すSRV(VertexShaderのt0に渡す)
	D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};
};


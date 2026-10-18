#pragma once
#include "Base/ComPtr.h"
#include "Math/DirectStruct.h"   // VertexData, Matrix4x4, Vector4
#include "Math/Transform.h"   // Transform(scale / rotate / translate)
#include <d3d12.h>
#include <cstdint>

class Camera;

/// <summary>
/// 板ポリを大量に描く(インスタンシング)クラス。
/// 粒の行列・色は StructuredBuffer(SRV)に並べてGPUへ渡し、1回のDrawInstancedで全部描く
/// </summary>

class ParticleSystem
{
public:
	// 1回で描ける最大数(バッファの大きさ)。足りなければ増やすだけでよい
	static constexpr uint32_t kMaxInstance = 1024;
	
	// SRVを置くDescriptorHeapの番号。ImGuiが0番、TextureManagerが1番から増えていくので、末尾(127番)を使う
	static constexpr uint32_t kSrvIndex = 127;

	/// <summary>
	/// 板ポリの頂点バッファ、粒の配列バッファ、SRVを作る(Engine::Initializeのあとに1回呼ぶ)
	/// </summary>
	void Initialize();


	/// <summary>
	/// 粒を動かして、生きている粒だけをGPU用バッファに詰める(毎フレーム、Drawより前に呼ぶ)
	/// </summary>
	/// <param name="deltaTime">前フレームからの経過時間(秒)</param>
	void Update(float deltaTime);

	/// <summary>
	/// 粒を描く(カメラは、Updateで更新済みのもの)
	/// </summary>
	/// <param name="camera">描画に使うカメラ</param>
	/// <param name="textureHandle">テクスチャ。-1なら白1x1</param>
	void Draw(const Camera& camera, int textureHandle = -1);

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

	//kMaxInstance以下にすること
	// 粒を作る関数(乱数生成器は、使い回す)
	static Particle MakeNewParticle();

	// 粒の最大数(kMaxInstance以下にすること)
	static constexpr uint32_t kNumMaxInstance = 10;
	static_assert(kNumMaxInstance <= kMaxInstance, "kNumMaxInstanceがkMaxInstanceを超えている");

	Particle particles_[kNumMaxInstance]{};
	uint32_t numInstance_ = 0;   // 今フレーム描く数(生きている粒の数)

	// 板ポリ(6頂点)
	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// 粒の配列(Upload Heap。Mapしたまま持ち続ける)
	ComPtr<ID3D12Resource> instancingResource_;
	ParticleForGPU* instancingData_ = nullptr;

	// 粒の配列を指すSRV(VertexShaderのt0に渡す)
	D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};
};


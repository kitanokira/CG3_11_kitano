#pragma once
#include "Base/ComPtr.h"
#include "Math/DirectStruct.h"   // VertexData, Matrix4x4, Vector4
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
	/// 粒を描く(カメラは、Updateで更新済みのもの)
	/// </summary>
	/// <param name="camera">描画に使うカメラ</param>
	/// <param name="textureHandle">テクスチャ。-1なら白1x1</param>
	void Draw(const Camera& camera, int textureHandle = -1);

private:
	// GPUに渡す、粒1個ぶんのデータ。Particle.VS.hlslのParticleForGPUと同じ並び
	struct ParticleForGPU {
		Matrix4x4 world;
		Vector4 color;
	};

	static_assert(sizeof(ParticleForGPU) == 80, "Particle.VS.hlslのParticleForGPUと大きさが違う");

	//kMaxInstance以下にすること
	static constexpr uint32_t kNumInstance = 10;
	static_assert(kNumInstance <= kMaxInstance, "kNumInstanceがkMaxInstanceを超えている");

	// 板ポリ(6頂点)
	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// 粒の配列(Upload Heap。Mapしたまま持ち続ける)
	ComPtr<ID3D12Resource> instancingResource_;
	ParticleForGPU* instancingData_ = nullptr;

	// 粒の配列を指すSRV(VertexShaderのt0に渡す)
	D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};
};


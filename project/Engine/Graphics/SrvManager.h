#pragma once
#include <d3d12.h>
#include <cstdint>
#include<vector>
#include<deque>
#include <memory>
#include "Base/ComPtr.h"

/// <summary>
/// SRVヒープを管理するクラス(座席表の管理人)
/// ImGui・TextureManager・ParticleManager(パーティクルグループごと)などが、1つのSRVヒープを番号が重ならないように共有するための窓口。
/// SRVを作りたい人は、番号を自分で決めずに、必ずAllocate()でもらうこと
/// </summary>
class SrvManager
{
public:

	static SrvManager* GetInstance();

	/// <summary>
	/// 終了処理(Engineのfinalizeで、DirectXCommonより先に呼ぶ)
	/// </summary>
	static void Terminate();

	/// <summary>
	/// 初期化(DirectXCommon::Initializeの後に、1回だけ呼ぶ)
	/// </summary>
	void Initialize();

	/// <summary>
	/// 描画前の処理(SRVヒープをセットする。1フレームに1回だけ呼ぶ)
	/// </summary>
	void PreDraw();

	// 空き番号を1つ確保して返す(0番から順に配る)
	uint32_t Allocate();

	// 番号を返す GPUが使い終わってから、空きに戻る)
	void Free(uint32_t index);
	// ImGui用。デスクリプタハンドルから番号を逆算して、Free(index)と同じ処理をする
	void Free(D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle);

	// まだ確保できるか(ヒープに空きがあるか)
	bool CanAllocate() const;

	// 指定番号のCPU / GPUデスクリプタハンドルを取得する
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index) const;

	// 指定番号に、テクスチャ(2D)用のSRVを作る
	void CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* resource,
		DXGI_FORMAT format, UINT mipLevels);

	// 指定番号に、StructuredBuffer用のSRVを作る
	void CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* resource,
		UINT numElements, UINT structureByteStride);

	// SRVヒープそのものを取得する(ImGuiの初期化に渡す用)
	ID3D12DescriptorHeap* GetDescriptorHeap() const;

private:

	static std::unique_ptr<SrvManager> sInstance_;

	// シングルトンなのでコピー禁止＋コンストラクタ/デストラクタを外から呼べないようにする
public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class SrvManager;
	};
	explicit SrvManager(ConstructorKey) {}

private:
	~SrvManager() = default;
	SrvManager(const SrvManager&) = delete;
	SrvManager& operator=(const SrvManager&) = delete;
	friend std::default_delete<SrvManager>;

	// SRVヒープの大きさ(ディスクリプタの数)。足りなくなったら、ここを増やすだけでよい
	static constexpr uint32_t kMaxSRVCount = 256;

	// SRV用のヒープ。SRVはShader内から触るものなので、ShaderVisibleはtrue
	ComPtr<ID3D12DescriptorHeap> descriptorHeap_;

	// デスクリプタ1個分のサイズ(Initializeで取得して保存する)
	uint32_t descriptorSize_ = 0;

	// GPUの完了待ちの番号(「この値を超えたら再利用してよい」という付箋つき)
	struct PendingFree {
		uint32_t index;
		uint64_t fenceValue;
	};

	// 完了済みのものを、保留リストから空きリストへ移す
	void ProcessPendingFrees();
	
	uint32_t useIndex_ = 0;                  // 次に配るSRVの番号
	std::vector<uint32_t> freeIndices_;      // 再利用できる番号(後ろから取り出す)
	std::deque<PendingFree> pendingFrees_;   // 完了待ちの番号(古い順に並ぶ)
	std::vector<bool> allocated_;            // 番号ごとの「使用中」フラグ(二重Freeを見つける用)
};

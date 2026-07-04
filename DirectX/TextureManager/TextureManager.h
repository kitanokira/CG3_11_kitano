#pragma once
#include <string>
#include <unordered_map>
#include <d3d12.h>
#include <wrl.h>
#include"../ComPtr.h"
#include <DirectXTex/DirectXTex.h>

class TextureManager
{
public:
	TextureManager(         
		ID3D12Device* device,
		ID3D12GraphicsCommandList* commandList,
		ID3D12DescriptorHeap* srvDescriptorHeap);
	~TextureManager();
	

	// テクスチャを名前付きで読み込む
	// 名前をキーにすることで後からGetSRVHandleで取得できる
	uint32_t Load(const std::string& filePath);

	// 名前でSRVハンドルを取得する
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle(uint32_t textureHandle);

	// ExecuteCommandList後に呼ぶ
	// intermediateResourceはGPUに転送するための一時的なリソースなので、転送が終わったらまとめてReleaseする
	void ReleaseIntermediateResources();

private:
	// テクスチャ1枚分のデータをまとめた構造体
	struct TextureData {
		ComPtr<ID3D12Resource> resource;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
	};

	// コンストラクタで受け取ったものを保持しておく
	ID3D12Device* device_ = nullptr;     
	ID3D12GraphicsCommandList* commandList_ = nullptr;
	ID3D12DescriptorHeap* srvDescriptorHeap_ = nullptr;

	// 次にSRVを作る場所のインデックス
	// 0番はImGuiが使っているので1から始める
	// Loadするたびに1ずつ増えていく
	UINT srvIndex_ = 1;

	// 読み込んだテクスチャをまとめて保持
	// vectorのindexがそのままハンドル(Loadの戻り値)になる
	std::vector<TextureData> textures_;

	// ファイルパス→ハンドルのキャッシュ(重複読み込み防止)
	std::unordered_map<std::string, uint32_t> pathToHandle_;

	// intermediateResourceをまとめて管理
	std::vector<ComPtr<ID3D12Resource>> intermediateResources_;

	/*=====================================
	内部処理（privateにしてLoad()の中だけで使う）
	=====================================*/
	//Textureデータを読む
	DirectX::ScratchImage LoadTexture(const std::string& filePath);
	//TextureResourceを作る
	ComPtr<ID3D12Resource> CreateTextureResource(const DirectX::TexMetadata& metadata);

	//TextureResourceにデータを転送する
	[[nodiscard]]//転送に失敗したらfalseを返す
	ComPtr<ID3D12Resource> UploadTextureData(
		ID3D12Resource* texture,
		const DirectX::ScratchImage& mipImages);
	//SRVを作成する
	D3D12_GPU_DESCRIPTOR_HANDLE CreateSRV(
		ID3D12Resource* textureResource,
		const DirectX::TexMetadata& metadata);

	//SRVを作るためのDescriptorHeapの場所を決める
	ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);

	//DescriptorHeapの場所を決めるのを関数化
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap,uint32_t descriptorSize, uint32_t index);
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap,uint32_t descriptorSize, uint32_t index);
};


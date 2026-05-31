#pragma once
#include <string>
#include <unordered_map>
#include <d3d12.h>
#include <DirectXTex/DirectXTex.h>

class TextureManager
{
public:
	// Initialize/Finalizeで初期化・終了を管理
	// deviceやcommandListを毎回引数で渡さなくて済むようになる
	static void Initialize(
		ID3D12Device* device,
		ID3D12GraphicsCommandList* commandList,
		ID3D12DescriptorHeap* srvDescriptorHeap);

	static void Finalize(); // 全リソースをまとめてRelease

	// テクスチャを名前付きで読み込む
	// 名前をキーにすることで後からGetSRVHandleで取得できる
	static void Load(const std::string& name, const std::string& filePath);

	// 名前でSRVハンドルを取得する
	static D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle(const std::string& name);

	// ExecuteCommandList後に呼ぶ
	// intermediateResourceはGPUに転送するための一時的なリソースなので、転送が終わったらまとめてReleaseする
	static void ReleaseIntermediateResources();

private:
	// テクスチャ1枚分のデータをまとめた構造体
	struct TextureData {
		ID3D12Resource* resource = nullptr;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
	};

	// Initializeで受け取ったものを保持しておく
	// staticにすることでLoad()などから毎回引数なしで使える
	static ID3D12Device* device_;
	static ID3D12GraphicsCommandList* commandList_;
	static ID3D12DescriptorHeap* srvDescriptorHeap_;

	// 次にSRVを作る場所のインデックス
	// 0番はImGuiが使っているので1から始める
	// Loadするたびに1ずつ増えていく
	static UINT srvIndex_;

	// 名前をキーにしてTextureDataを管理するmap
	// unordered_mapはキーから値を素早く検索できるコンテナ
	static std::unordered_map<std::string, TextureData> textures_;
	// intermediateResourceをまとめて管理
	static std::vector<ID3D12Resource*> intermediateResources_;

	/*=====================================
	内部処理（privateにしてLoad()の中だけで使う）
	=====================================*/
	//Textureデータを読む
	static DirectX::ScratchImage LoadTexture(const std::string& filePath);
	//TextureResourceを作る
	static ID3D12Resource* CreateTextureResource(const DirectX::TexMetadata& metadata);
	//TextureResourceにデータを転送する
	[[nodiscard]]//転送に失敗したらfalseを返す
	static ID3D12Resource* UploadTextureData(
		ID3D12Resource* texture,
		const DirectX::ScratchImage& mipImages);
	//SRVを作成する
	static D3D12_GPU_DESCRIPTOR_HANDLE CreateSRV(
		ID3D12Resource* textureResource,
		const DirectX::TexMetadata& metadata);
	//SRVを作るためのDescriptorHeapの場所を決める
	static ID3D12Resource* CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);

	//DescriptorHeapの場所を決めるのを関数化
	static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap,uint32_t descriptorSize, uint32_t index);
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap,uint32_t descriptorSize, uint32_t index);
};


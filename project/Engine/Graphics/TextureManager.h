#pragma once
#include <string>
#include <unordered_map>
#include <d3d12.h>
#include <wrl.h>
#include<memory>
#include"Base/ComPtr.h"
#include <DirectXTex/DirectXTex.h>

class TextureManager
{
public:

	/// <summary>
	/// シングルトンインスタンスの取得
	/// </summary>
	static TextureManager* GetInstance();

	/// <summary>
	/// 終了処理(Engineのfinalizeで呼ぶ)
	/// </summary>
	static void Terminate();


	/// <summary>
	/// 初期化(device等を渡す。最初に1回だけ呼ぶ)
	/// </summary>
	void Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* commandList);

	// テクスチャを名前付きで読み込む
	// 名前をキーにすることで後からGetSRVHandleで取得できる
	// isSRGB: true=色の画像(既定。GPUが読むとき、sRGBから線形へ直す) / false=数値の画像(法線マップなど。値をそのまま読む)
	// 同じパスを、違う指定で2回読むことはできない(最初の指定でキャッシュされる)
	uint32_t Load(const std::string& filePath, bool isSRGB = true);

	// 1x1の白テクスチャを生成する(テクスチャ省略時のデフォルト用)
	uint32_t CreateWhiteTexture1x1();
	//Get
	uint32_t GetWhiteTextureHandle() const {
		return whiteTextureHandle_;
	}
	D3D12_GPU_DESCRIPTOR_HANDLE GetWhiteTextureSRVHandle() const;

	// 名前でSRVハンドルを取得する
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle(uint32_t textureHandle);

	// テクスチャのメタデータ(幅・高さなど)を取得する
	const DirectX::TexMetadata& GetMetaData(uint32_t textureHandle) const;

	//外で作った画像(RenderTextureなど)をテクスチャとして登録。　
	uint32_t RegisterExternalTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle,
		uint32_t width, uint32_t height, DXGI_FORMAT format);

	//登録を外す。(はずした後使うとassertが発生)
	void UnregisterExternalTexture(uint32_t textureHandle);

	// ExecuteCommandList後に呼ぶ
	// intermediateResourceはGPUに転送するための一時的なリソースなので、転送が終わったらまとめてReleaseする
	void ReleaseIntermediateResources();

private:
	// テクスチャ1枚分のデータをまとめた構造体
	struct TextureData {
		ComPtr<ID3D12Resource> resource;
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
		DirectX::TexMetadata metadata{}; // 画像の幅・高さなどの情報
	};

	static std::unique_ptr<TextureManager> sInstance_;

	// シングルトンなのでコピー禁止＋コンストラクタ/デストラクタを外から呼べないようにする
public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class TextureManager;
	};
	explicit TextureManager(ConstructorKey) {}

private:
	~TextureManager() = default;
	TextureManager(const TextureManager&) = delete;
	TextureManager& operator=(const TextureManager&) = delete;
	friend std::default_delete<TextureManager>;

	// コンストラクタで受け取ったものを保持しておく
	ID3D12Device* device_ = nullptr;
	ID3D12GraphicsCommandList* commandList_ = nullptr;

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

	// ScratchImageからTextureDataを作ってtextures_に登録し、ハンドルを返す
	uint32_t RegisterTexture(const DirectX::ScratchImage& image);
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

	//Textureデータを読む
	DirectX::ScratchImage LoadTexture(const std::string& filePath, bool isSRGB);

	//SRVを作るためのDescriptorHeapの場所を決める
	ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);

	// 白テクスチャのハンドルをキャッシュしておく(-1未満はまだ未生成の意味)
	bool hasWhiteTexture_ = false;
	uint32_t whiteTextureHandle_ = 0;
};


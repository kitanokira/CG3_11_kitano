#include"TextureManager.h"
#include <cassert>
#include "Base/StringUtility.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include<DirectXTex/d3dx12.h>
#include<vector>

std::unique_ptr<TextureManager> TextureManager::sInstance_ = nullptr;

TextureManager* TextureManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<TextureManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void TextureManager::Terminate() {
	sInstance_.reset();
}

void TextureManager::Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* commandList) {
	device_ = device;
	commandList_ = commandList;
}


//===================================================
// テクスチャを名前付きで読み込む
uint32_t TextureManager::Load(const std::string& filePath, bool isSRGB) {

	auto it = pathToHandle_.find(filePath);
	if (it != pathToHandle_.end()) {
		return it->second;
	}

	DirectX::ScratchImage mipImages = LoadTexture(filePath, isSRGB);

	uint32_t handle = RegisterTexture(mipImages);

	pathToHandle_[filePath] = handle;

	return handle;
}

//===================================================
// 1x1の白テクスチャを生成する(テクスチャ省略時のデフォルト用)
uint32_t TextureManager::CreateWhiteTexture1x1() {

	// 既に作成済みならそのハンドルを返す(重複生成防止)
	if (hasWhiteTexture_) {
		return whiteTextureHandle_;
	}

	// 1x1、RGBA各8bit、ミップマップなしの画像データを自前で用意する
	DirectX::ScratchImage image{};
	[[maybe_unused]] HRESULT hr = image.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, 1, 1, 1, 1);
	assert(SUCCEEDED(hr));

	// 1ピクセル分の色データを書き込む(RGBA = 255,255,255,255 = 真っ白)
	const DirectX::Image* img = image.GetImage(0, 0, 0);
	uint8_t* pixel = img->pixels;
	pixel[0] = 255; // R
	pixel[1] = 255; // G
	pixel[2] = 255; // B
	pixel[3] = 255; // A

	uint32_t handle = RegisterTexture(image);

	// キャッシュしておく
	whiteTextureHandle_ = handle;
	hasWhiteTexture_ = true;

	return handle;
}

//==================================================
// white1x1をSRVハンドルで返す
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetWhiteTextureSRVHandle()const {
	assert(hasWhiteTexture_);

	return textures_[whiteTextureHandle_].srvHandleGPU;
}

//===================================================
// 名前でSRVハンドルを取得する
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSRVHandle(uint32_t textureHandle) {
	assert(textureHandle < textures_.size());
	assert(textures_[textureHandle].srvHandleGPU.ptr != 0);   // 外した(空にした)ハンドルを使ったら止める
	return textures_[textureHandle].srvHandleGPU;
}

//===================================================
// テクスチャのメタデータ(幅・高さなど)を取得する
const DirectX::TexMetadata& TextureManager::GetMetaData(uint32_t textureHandle) const {
	assert(textureHandle < textures_.size());
	return textures_[textureHandle].metadata;
}

//==================================================
//外で作った画像をテクスチャとして登録
uint32_t TextureManager::RegisterExternalTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle,
	uint32_t width, uint32_t height, DXGI_FORMAT format) {
	// resourceは空のまま(持ち主は呼び出し側)。SRVの場所と、大きさ・形式だけを控える
	TextureData data{};
	data.srvHandleGPU = srvHandle;
	data.metadata.width = width;
	data.metadata.height = height;
	data.metadata.depth = 1;
	data.metadata.arraySize = 1;
	data.metadata.mipLevels = 1;
	data.metadata.format = format;
	data.metadata.dimension = DirectX::TEX_DIMENSION_TEXTURE2D;

	const uint32_t handle = static_cast<uint32_t>(textures_.size());   // 足す前の行数 = 新しい行の番号
	textures_.push_back(data);
	return handle;

}

//===================================================
// 登録を外す(行は残し、中身だけ空にする。ハンドルは再利用しない)
void TextureManager::UnregisterExternalTexture(uint32_t textureHandle) {
	assert(textureHandle < textures_.size());
	textures_[textureHandle] = TextureData{};
}

//===================================================
// ExecuteCommandList後に呼ぶ
void TextureManager::ReleaseIntermediateResources() {
	intermediateResources_.clear();
}

/*=====================
privateな内部処理
======================*/
//Textureデータを読む
DirectX::ScratchImage TextureManager::LoadTexture(const std::string& filePath, bool isSRGB) {
	//テクスチャを読み込んでプログラムを扱えるようにする
	DirectX::ScratchImage image{};
	std::wstring filePathW = StringUtility::ConvertString(filePath);
	// 色の画像は、sRGBとして読む。数値の画像は、画像にsRGBの印があっても無視して、値をそのまま読む
	const DirectX::WIC_FLAGS wicFlags = isSRGB ? DirectX::WIC_FLAGS_FORCE_SRGB : DirectX::WIC_FLAGS_IGNORE_SRGB;
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), wicFlags, nullptr, image);
	assert(SUCCEEDED(hr));

	//ミニマップを生成する
	DirectX::ScratchImage mipImages{};
	// 縮小の平均も、同じ空間で行う(色の画像=sRGB、数値の画像=そのまま)
	const DirectX::TEX_FILTER_FLAGS mipFilter = isSRGB ? DirectX::TEX_FILTER_SRGB : DirectX::TEX_FILTER_DEFAULT;
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), mipFilter, 0, mipImages);
	assert(SUCCEEDED(hr));

	return mipImages;
}

//TextureResourceを作る
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::CreateTextureResource(const DirectX::TexMetadata& metadata) {

	//metadataを基にResourceの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = UINT(metadata.width);//Tectureの幅
	resourceDesc.Height = UINT(metadata.height);//Textureの高さ
	resourceDesc.MipLevels = UINT16(metadata.mipLevels);//mipmapの数
	resourceDesc.DepthOrArraySize = UINT16(metadata.arraySize);//奥行きor配列Textureの配列数
	resourceDesc.Format = metadata.format;//TextureのFormat
	resourceDesc.SampleDesc.Count = 1;//サンプリングカウント　1固定
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION(metadata.dimension);//Textureの次元数。普段使っているのは2次元

	// 利用するHeapの設定　非常に特殊な運用
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;//GPUがアクセスするためのHeap

	//Resourceの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	[[maybe_unused]] HRESULT hr = device_->CreateCommittedResource(
		&heapProperties,//Heapの設定
		D3D12_HEAP_FLAG_NONE,//Heapの特殊な設定。特になし
		&resourceDesc,//Resourceの設定
		D3D12_RESOURCE_STATE_COPY_DEST,//初回のResource。Tectureは基本読むだけ
		nullptr,//Clearの最適地。使わないのでnullptr
		IID_PPV_ARGS(&resource));//作成するResoureポインタへのポインタ
	assert(SUCCEEDED(hr));
	resource->SetName(L"TextureResource");
	return resource;

}

//TextureResourceにデータを転送する
[[nodiscard]]
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::UploadTextureData(
	ID3D12Resource* texture, const DirectX::ScratchImage& mipImages) {

	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	//読み込んだデータからDirectx12用のSubresourceを作る
	DirectX::PrepareUpload(device_, mipImages.GetImages(), mipImages.GetImageCount(), mipImages.GetMetadata(), subresources);
	//Subresourceの数を基に,コピー元となるIntermediateResourceのサイズを求める
	uint64_t intermediateSize = GetRequiredIntermediateSize(texture, 0, UINT(subresources.size()));
	//計算したサイズでintermediateResourceを作る
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = CreateBufferResource(device_, intermediateSize);

	//データ転送をコマンドに積む
	UpdateSubresources(commandList_, texture, intermediateResource.Get(), 0, 0, UINT(subresources.size()), subresources.data());

	//Textureへの転送後は利用できるように、D3D12_RESOURCE_STATE_COPY_DESTからD3D12_RESOURCE_STATE_GENERIC_READにResourceStateを変更する
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = texture;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
	commandList_->ResourceBarrier(1, &barrier);

	return intermediateResource;
}

// SRVを作成する
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::CreateSRV(
	ID3D12Resource* textureResource,
	const DirectX::TexMetadata& metadata
) {
	auto* srvManager = SrvManager::GetInstance();

	// 最大テクスチャ枚数を超えて読み込もうとしたら停止させる
	assert(srvManager->CanAllocate());

	// SRVを作る場所の番号は、SrvManagerから空き番号をもらう
	const uint32_t srvIndex = srvManager->Allocate();

	// metadataを基に、その番号にSRVを作成する
	srvManager->CreateSRVforTexture2D(srvIndex, textureResource, metadata.format, UINT(metadata.mipLevels));

	return srvManager->GetGPUDescriptorHandle(srvIndex);
}

//===================================================
// ScratchImageからTextureDataを作り、textures_に登録する(Load/CreateWhiteTexture1x1共通処理)
uint32_t TextureManager::RegisterTexture(const DirectX::ScratchImage& mipImages) {
	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();

	// 1. TextureResourceを作る
	ComPtr<ID3D12Resource> textureResource = CreateTextureResource(metadata);

	// 2. データを転送する
    ComPtr<ID3D12Resource> intermediateResource = UploadTextureData(textureResource.Get(), mipImages);
	intermediateResources_.push_back(intermediateResource);

	// 3. SRVを作成する
	D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = CreateSRV(textureResource.Get(), metadata);

	// 4. TextureDataとして保存
	TextureData data;
	data.resource = textureResource;
	data.srvHandleGPU = gpuHandle;
	data.metadata = metadata;
	uint32_t handle = static_cast<uint32_t>(textures_.size());
	textures_.push_back(data);

	// 5. ロード専用コマンドリストを実行して転送完了を待ち、一時リソースを片付ける
	//    (描画用コマンドリストとは別なので、フレームの途中で呼んでも安全)
	DirectXCommon::GetInstance()->ExecuteUploadCommandList();
	ReleaseIntermediateResources();

	return handle;
}

//=======================================================
//SRVを作るためのDescriptorHeapの場所を決める
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::CreateBufferResource(
	ID3D12Device* device, size_t sizeInBytes) {
	HRESULT hr;
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;//UploadHeapを使う
	//頂点リソースの設定
	D3D12_RESOURCE_DESC vertexResourceDesc{};
	//バッファリソース。テクスチャの場合はまた別の設定をする
	vertexResourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	vertexResourceDesc.Width = sizeInBytes;// リソースのサイズ。今回はVector4を３頂点分
	//バッファの場合はこれからは１にする決まり
	vertexResourceDesc.Height = 1;
	vertexResourceDesc.DepthOrArraySize = 1;
	vertexResourceDesc.MipLevels = 1;
	vertexResourceDesc.SampleDesc.Count = 1;
	//バッファの場合はこれにする決まり
	vertexResourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	//実際に頂点リソースを作る
	Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
	hr = device->CreateCommittedResource(&uploadHeapProperties, D3D12_HEAP_FLAG_NONE,
		&vertexResourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));

	return resource;
}

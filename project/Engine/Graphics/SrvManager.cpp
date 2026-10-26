#include "SrvManager.h"
#include "DirectXCommon.h"
#include <cassert>

std::unique_ptr<SrvManager> SrvManager::sInstance_ = nullptr;

SrvManager* SrvManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<SrvManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void SrvManager::Terminate() {
	sInstance_.reset();
}

//===================================================
// 初期化
void SrvManager::Initialize() {
	auto* dx = DirectXCommon::GetInstance();

	// SRV用のヒープを作る(kMaxSRVCount個。SRVはShader内から触るものなので、ShaderVisibleはtrue)
	descriptorHeap_ = dx->CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kMaxSRVCount, true);

	// デスクリプタ1個分のサイズを取得しておく
	descriptorSize_ = dx->GetDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}

//===================================================
// 描画前の処理
void SrvManager::PreDraw() {
	// SRVヒープは、1フレームに一度だけ設定すればよい(切り替えは重い処理のため)
	ID3D12DescriptorHeap* descriptorHeaps[] = { descriptorHeap_.Get() };
	DirectXCommon::GetInstance()->GetCommandList()->SetDescriptorHeaps(1, descriptorHeaps);
}

//===================================================
// 空き番号の確保
uint32_t SrvManager::Allocate() {
	// ヒープの大きさを超えたら、ここで止める(超えると、メモリの外に書いてしまうため)
	assert(CanAllocate() && "SRVヒープが一杯です。kMaxSRVCountを増やしてください");

	// 今の番号を返してから、次の番号に進める
	return useIndex_++;
}

bool SrvManager::CanAllocate() const {
	return useIndex_ < kMaxSRVCount;
}

//===================================================
// デスクリプタハンドルの取得(先頭 + デスクリプタ1個分のサイズ × 番号)
D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetCPUDescriptorHandle(uint32_t index) const {
	assert(index < kMaxSRVCount);
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = descriptorHeap_->GetCPUDescriptorHandleForHeapStart();
	handleCPU.ptr += static_cast<SIZE_T>(descriptorSize_) * index;
	return handleCPU;
}

D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetGPUDescriptorHandle(uint32_t index) const {
	assert(index < kMaxSRVCount);
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = descriptorHeap_->GetGPUDescriptorHandleForHeapStart();
	handleGPU.ptr += static_cast<UINT64>(descriptorSize_) * index;
	return handleGPU;
}

//===================================================
// SRVの作成(テクスチャ用)
void SrvManager::CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* resource,
	DXGI_FORMAT format, UINT mipLevels) {

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; // Defaultのマッピング
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;                      // 2Dテクスチャ
	srvDesc.Texture2D.MipLevels = mipLevels;

	DirectXCommon::GetInstance()->GetDevice()->CreateShaderResourceView(
		resource, &srvDesc, GetCPUDescriptorHandle(srvIndex));
}

//===================================================
// SRVの作成(StructuredBuffer用)
void SrvManager::CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* resource,
	UINT numElements, UINT structureByteStride) {

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;                                       // 構造体の並びは自由なので「不明」
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;                         // TextureではなくBufferとして使う
	srvDesc.Buffer.FirstElement = 0;                                            // 先頭から
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	srvDesc.Buffer.NumElements = numElements;                                   // 要素の数
	srvDesc.Buffer.StructureByteStride = structureByteStride;                   // 1要素の大きさ

	DirectXCommon::GetInstance()->GetDevice()->CreateShaderResourceView(
		resource, &srvDesc, GetCPUDescriptorHandle(srvIndex));
}

//===================================================
// SRVヒープそのものを返す
ID3D12DescriptorHeap* SrvManager::GetDescriptorHeap() const {
	return descriptorHeap_.Get();
}

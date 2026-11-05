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

	// 空き番号の管理用配列を初期化する
	allocated_.assign(kMaxSRVCount, false);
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

	//完了済みの保留を、空きリストへ移す
	ProcessPendingFrees();

	uint32_t index = 0;
	if (!freeIndices_.empty()) {
		//空きリストがあれば、そこから取る
		index = freeIndices_.back();
		freeIndices_.pop_back();
	}
	else {
		//なければ、今まで通り新しい番号を配る
		assert(useIndex_ < kMaxSRVCount && "SRVヒープが一杯です。kMaxSRVCountを増やしてください");
		index = useIndex_++;
	}

	allocated_[index] = true;
	return index;
}

//=================================================
// 番号の解放(Free)
void SrvManager::Free(uint32_t index) {
	assert(index < kMaxSRVCount);
	assert(allocated_[index] && "二重Free、または確保していない番号です");

	allocated_[index] = false;   // ここで「持ち主がいない」にしておく(二重Freeを、保留中でも検出する)
	pendingFrees_.push_back({ index, DirectXCommon::GetInstance()->GetNextFenceValue() });
}

void SrvManager::Free(D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle) {
	const UINT64 heapStart = descriptorHeap_->GetGPUDescriptorHandleForHeapStart().ptr;//0番の枠の場所
	assert(gpuHandle.ptr >= heapStart);

	const UINT64 offset = gpuHandle.ptr - heapStart;//先頭からの距離を出す
	assert(offset % descriptorSize_ == 0);   // 割り切れない = このヒープのハンドルではない

	Free(static_cast<uint32_t>(offset / descriptorSize_));
}

bool SrvManager::CanAllocate() const {
	// 空きリストにあるか、新しい番号が残っていれば確保できる
	// (保留中のものは、GPUの完了確認が要るので、ここでは数えない)
	return !freeIndices_.empty() || useIndex_ < kMaxSRVCount;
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

//===================================================
//完了済みのものを飽きリストに移す。
void SrvManager::ProcessPendingFrees() {
	const uint64_t completed = DirectXCommon::GetInstance()->GetCompletedFenceValue();

	while (!pendingFrees_.empty() && pendingFrees_.front().fenceValue <= completed) {
		freeIndices_.push_back(pendingFrees_.front().index);
		pendingFrees_.pop_front();
	}
}
#include "RenderTexture.h"
#include <cassert>
#include "Graphics/DirectXCommon.h"
#include "Graphics/SrvManager.h"
#include "Graphics/TextureManager.h"

namespace {
// リソースバリア(状態の切り替え)を、コマンドリストに積む
void TransitionBarrier(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource,
	D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = resource;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = before;
	barrier.Transition.StateAfter = after;
	commandList->ResourceBarrier(1, &barrier);
}
}

RenderTexture::~RenderTexture() {
	if (!isInitialized_) {
		return;   // 何も確保していないので、何もしない
	}
	// 表から外す(外さないと、再利用された枠の、別の画像が映ってしまう)→ 枠を返す
	TextureManager::GetInstance()->UnregisterExternalTexture(textureHandle_);
	SrvManager::GetInstance()->Free(srvIndex_);
}

void RenderTexture::Initialize(uint32_t width, uint32_t height, const Vector4& clearColor) {
	assert(!isInitialized_ && "RenderTextureを2回Initializeしました");
	assert(width > 0 && height > 0);

	DirectXCommon* dx = DirectXCommon::GetInstance();
	width_ = width;
	height_ = height;
	clearColor_ = clearColor;

	// ── ビューポートとシザリング矩形(この画像の大きさ)。Beginのたびに使うので、ここで1回だけ作る ──
	viewport_.TopLeftX = 0.0f;
	viewport_.TopLeftY = 0.0f;
	viewport_.Width = static_cast<float>(width);
	viewport_.Height = static_cast<float>(height);
	viewport_.MinDepth = 0.0f;
	viewport_.MaxDepth = 1.0f;
	scissorRect_.left = 0;
	scissorRect_.top = 0;
	scissorRect_.right = static_cast<LONG>(width);
	scissorRect_.bottom = static_cast<LONG>(height);

	// ── 1. 色の画像を作る ──
	// 形式は画面と同じ(今あるパイプラインが、そのまま使える)。作った直後は「読める」状態
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = DirectXCommon::kRtvFormat;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;   // 描き先にできる、という通知

	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;                   // VRAM上に作る

	// 最適なクリア値。Beginのクリア色と同じにする(違うと、デバッグ層が警告を出す)
	D3D12_CLEAR_VALUE clearValue{};
	clearValue.Format = DirectXCommon::kRtvFormat;
	clearValue.Color[0] = clearColor.x;
	clearValue.Color[1] = clearColor.y;
	clearValue.Color[2] = clearColor.z;
	clearValue.Color[3] = clearColor.w;

	[[maybe_unused]] HRESULT hr = dx->GetDevice()->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,   // 作った直後は「読める」状態
		&clearValue,
		IID_PPV_ARGS(&colorResource_));
	assert(SUCCEEDED(hr));
	colorResource_->SetName(L"RenderTexture(Color)");

	// ── 2. 深度バッファを作る(DirectXCommonの関数。深度は読まないので、状態は常にDEPTH_WRITE) ──
	depthResource_ = dx->CreateDepthStencilTextureResource(static_cast<int32_t>(width), static_cast<int32_t>(height));

	// ── 3. RTV / DSV を、自分専用の小さなヒープに作る ──
	rtvHeap_ = dx->CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, false);
	dsvHeap_ = dx->CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1, false);
	rtvHandle_ = rtvHeap_->GetCPUDescriptorHandleForHeapStart();   // 1枠だけなので、先頭
	dsvHandle_ = dsvHeap_->GetCPUDescriptorHandleForHeapStart();

	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = DirectXCommon::kRtvFormat;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	dx->GetDevice()->CreateRenderTargetView(colorResource_.Get(), &rtvDesc, rtvHandle_);

	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DirectXCommon::kDsvFormat;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	dx->GetDevice()->CreateDepthStencilView(depthResource_.Get(), &dsvDesc, dsvHandle_);

	// ── 4. SRVを作り、TextureManagerの表に登録する(画像が先、SRVはその後) ──
	SrvManager* srvManager = SrvManager::GetInstance();
	assert(srvManager->CanAllocate());
	srvIndex_ = srvManager->Allocate();
	srvManager->CreateSRVforTexture2D(srvIndex_, colorResource_.Get(), DirectXCommon::kRtvFormat, 1);
	textureHandle_ = TextureManager::GetInstance()->RegisterExternalTexture(
		srvManager->GetGPUDescriptorHandle(srvIndex_), width, height, DirectXCommon::kRtvFormat);

	// ── 5. 一度クリアして、中身を決めておく(Beginの前に読んでも、決まった色が出る) ──
	ID3D12GraphicsCommandList* commandList = dx->GetCommandList().Get();
	const float color[4] = { clearColor.x, clearColor.y, clearColor.z, clearColor.w };
	TransitionBarrier(commandList, colorResource_.Get(),
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ClearRenderTargetView(rtvHandle_, color, 0, nullptr);
	TransitionBarrier(commandList, colorResource_.Get(),
		D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	isInitialized_ = true;
}

void RenderTexture::Begin() {
	assert(isInitialized_ && "Initializeの前に、Beginを呼びました");
	assert(!isBegun_ && "Beginを2回呼びました(Endを忘れていませんか)");

	ID3D12GraphicsCommandList* commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// 「読める」から「描ける」へ
	TransitionBarrier(commandList, colorResource_.Get(),
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

	// 描き先を、この画像にする
	commandList->OMSetRenderTargets(1, &rtvHandle_, false, &dsvHandle_);

	// 色と深度をクリアする
	const float color[4] = { clearColor_.x, clearColor_.y, clearColor_.z, clearColor_.w };
	commandList->ClearRenderTargetView(rtvHandle_, color, 0, nullptr);
	commandList->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	// ビューポートとシザリングを、この画像の大きさにする(画面の大きさのままだと、一部しか写らない)
	commandList->RSSetViewports(1, &viewport_);
	commandList->RSSetScissorRects(1, &scissorRect_);

	isBegun_ = true;
}

void RenderTexture::End() {
	assert(isBegun_ && "Beginを呼ばずに、Endを呼びました");

	ID3D12GraphicsCommandList* commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// 「描ける」から「読める」へ戻す
	TransitionBarrier(commandList, colorResource_.Get(),
		D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	// 描き先を、画面に戻す(RTV・DSV・ビューポート・シザリング)
	DirectXCommon::GetInstance()->BindBackBuffer();

	isBegun_ = false;
}

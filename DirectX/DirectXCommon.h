#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include<dxgidebug.h>
#include<cassert>
#include <cstdint>

#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")

class Triangle;//前方宣言

class DirectXCommon
{
public:

	//D3DInitializerだけ起動してDirectXを初期化する
	DirectXCommon();
	~DirectXCommon();

	//DirectXの細かい設定　3DInitializerのぞく
	void Initializer(const HWND& hwnd);

	//描画処理前
	void PreDraw(); // 青バック・バリア・RTVセット
	//描画処理後
	void PostDraw();   // バリア・Execute・Present・GPU待ち

	void ExecuteCommandList();//コマンドリストの内容を確定させてGPUに実行させる

	void WaitForGPU();//GPUが仕事を終えるのを待つ

	ID3D12GraphicsCommandList* GetCommandList() const {
		return commandList_;
	}

	//device渡す
	ID3D12Device* GetDevice() const;

	//SrvDescriptorHeapを渡す
	ID3D12DescriptorHeap* GetSrvDescriptorHeap() const;

private:

	void  D3DInitializer();
	void CommandQueue();
	void SwapChain(const HWND& hwnd);
	void DescriptorHeap();


	//バックバッファのリソースを作る関数
	ID3D12Resource* CreateDepthStencilTextureResource(
		ID3D12Device* device, int32_t width, int32_t height);

	//DescriptorHeap作成関数
	ID3D12DescriptorHeap* CreateDescriptorHeap(
		ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

	//終了時のコマンド
	void finalize();
	/*==========
	メンバー変数
	============*/
#pragma region メンバー変数
	//deviceを生成
	ID3D12Device* device_ = nullptr;
	IDXGIFactory7* dxgiFactory_ = nullptr;

	//初期値0でfenceを作る
	ID3D12Fence* fence_ = nullptr;
	UINT64 fenceValue_ = 0;
	HANDLE fenceEvent_ = nullptr;

	//コマンドキューを生成
	ID3D12CommandQueue* commandQueue_ = nullptr;
	//コマンドロケータを生成できる
	ID3D12CommandAllocator* commandAllocator_ = nullptr;
	//コマンドリストを作成
	ID3D12GraphicsCommandList* commandList_ = nullptr;

	//スワップチェーンの生成
	IDXGISwapChain4* swapChain_ = nullptr;

	// RTV用ディスクリプタヒープ
	ID3D12DescriptorHeap* rtvDescriptorHeap_ = nullptr;
	//SRV用のヒープでディスクリプタの数は128。SRVはsheader内から触るものなので、ShaderVisibleはtrue
	ID3D12DescriptorHeap* srvDescriptorHeap_ = nullptr;

	// スワップチェーンのバックバッファ2枚
	ID3D12Resource* swapChainResources_[2] = { nullptr };

	// バックバッファ2枚に対応するRTVハンドル
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[2]{};

	// 深度ステンシルバッファ
	ID3D12Resource* depthStencilResource_ = nullptr;
	// 深度ステンシルビュー用のディスクリプタヒープ
	ID3D12DescriptorHeap* dsvDescriptorHeap_ = nullptr;
};

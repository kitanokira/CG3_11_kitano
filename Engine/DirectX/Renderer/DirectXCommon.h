#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include<dxgidebug.h>
#include<cassert>
#include <cstdint>
#include <wrl.h> 
#include <memory>  
#include"../TextureManager/TextureManager.h"
#include"../ComPtr.h"

#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")


class Triangle;//前方宣言

class DirectXCommon
{
public:

	static DirectXCommon* GetInstance();
	static void Terminate();


	//DirectXの細かい設定　3DInitializerのぞく
	void Initializer(const HWND& hwnd);

	//描画処理前
	void PreDraw(); // 青バック・バリア・RTVセット
	//描画処理後
	void PostDraw();   // バリア・Execute・Present・GPU待ち

	void ExecuteCommandList();//コマンドリストの内容を確定させてGPUに実行させる

	void WaitForGPU();//GPUが仕事を終えるのを待つ

	const Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> GetCommandList() const;

	//device渡す
	const Microsoft::WRL::ComPtr<ID3D12Device> GetDevice() const;

	//SrvDescriptorHeapを渡す
	const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> GetSrvDescriptorHeap() const;

	ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);

private:

	DirectXCommon(const DirectXCommon&) = delete;
	DirectXCommon& operator=(const DirectXCommon&) = delete;
	static std::unique_ptr<DirectXCommon> sInstance_;

	DirectXCommon();
	~DirectXCommon();
	friend std::default_delete<DirectXCommon>;

	void  D3DInitializer();
	void CommandQueue();
	void SwapChain(const HWND& hwnd);
	void DescriptorHeap();


	//バックバッファのリソースを作る関数
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(
		ID3D12Device* device, int32_t width, int32_t height);

	//DescriptorHeap作成関数
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
		ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

	
	/*==========
	メンバー変数
	============*/
#pragma region メンバー変数
	//deviceを生成
	Microsoft::WRL::ComPtr<ID3D12Device> device_;
	Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;

	//初期値0でfenceを作る
	Microsoft::WRL::ComPtr<ID3D12Fence> fence_ = nullptr;
	UINT64 fenceValue_ = 0;
	HANDLE fenceEvent_ = nullptr;

	//コマンドキューを生成
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
	//コマンドロケータを生成できる
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
	//コマンドリストを作成
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;

	//スワップチェーンの生成
	Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;

	// RTV用ディスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap_;
	//SRV用のヒープでディスクリプタの数は128。SRVはsheader内から触るものなので、ShaderVisibleはtrue
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;

	// スワップチェーンのバックバッファ2枚
	Microsoft::WRL::ComPtr<ID3D12Resource> swapChainResources_[2];

	// バックバッファ2枚に対応するRTVハンドル
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[2]{};

	// 深度ステンシルバッファ
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;
	// 深度ステンシルビュー用のディスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;

};

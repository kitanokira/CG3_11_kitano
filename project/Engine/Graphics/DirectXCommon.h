#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include<dxgidebug.h>
#include<cassert>
#include <cstdint>
#include <memory>
#include <array>
#include <string>
#include <dxcapi.h>
#include"Base/ComPtr.h"

#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dxcompiler.lib")


class DirectXCommon
{
public:

	static DirectXCommon* GetInstance();
	static void Terminate();


	//DirectXの初期化(デバイスの生成はコンストラクタで行う)
	void Initialize(const HWND& hwnd);

	//描画処理前
	void PreDraw(); // 青バック・バリア・RTVセット
	//描画処理後
	void PostDraw();   // バリア・Execute・Present・GPU待ち

	void ExecuteCommandList();//コマンドリストの内容を確定させてGPUに実行させる

	//ロード専用コマンドリストを実行してGPUの完了を待つ(描画用コマンドリストには影響しない)
	void ExecuteUploadCommandList();

	void WaitForGPU();//GPUが仕事を終えるのを待つ

	const ComPtr<ID3D12GraphicsCommandList> GetCommandList() const;

	//ロード専用コマンドリストを渡す(テクスチャ転送用)
	const ComPtr<ID3D12GraphicsCommandList> GetUploadCommandList() const;

	//device渡す
	const ComPtr<ID3D12Device> GetDevice() const;

	//SrvDescriptorHeapを渡す
	const ComPtr<ID3D12DescriptorHeap> GetSrvDescriptorHeap() const;

	ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);

	// SRVの指定番号のCPUデスクリプタハンドルを取得する
	D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUDescriptorHandle(uint32_t index);
	// SRVの指定番号のGPUデスクリプタハンドルを取得する
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUDescriptorHandle(uint32_t index);

	// SRVヒープの空き番号を1つ確保して返す(0番はImGui用なので、1番から配る)
	// SRVを作りたい人は、番号を自分で決めずに、必ずここからもらうこと
	uint32_t AllocateSrvIndex();

	// シェーダーをコンパイルする(旧 DXCManager::CompileShader)
	ComPtr<IDxcBlob> CompileShader(
		const std::wstring& filePath,
		const wchar_t* profile);

private:

	DirectXCommon(const DirectXCommon&) = delete;
	DirectXCommon& operator=(const DirectXCommon&) = delete;
	static std::unique_ptr<DirectXCommon> sInstance_;

	DirectXCommon();
	~DirectXCommon();
	friend std::default_delete<DirectXCommon>;

	void InitializeDevice();
	void InitializeCommand();
	void InitializeSwapChain(const HWND& hwnd);
	void InitializeDepthBuffer();
	void InitializeDescriptorHeaps();
	void InitializeRenderTargetView();
	void InitializeDepthStencilView();
	void InitializeFence();
	void InitializeViewport();
	void InitializeScissorRect();
	void InitializeDXCCompiler();


	//バックバッファのリソースを作る関数
    ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(int32_t width, int32_t height);

	//DescriptorHeap作成関数
	ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
		D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

	// 指定番号のデスクリプタハンドルを取得する(メンバ変数を使わないのでstatic)
	static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(
		const ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index);
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(
		const ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index);

	// RTV・DSV用(内部の初期化専用)
	D3D12_CPU_DESCRIPTOR_HANDLE GetRTVCPUDescriptorHandle(uint32_t index);
	D3D12_CPU_DESCRIPTOR_HANDLE GetDSVCPUDescriptorHandle(uint32_t index);


	/*==========
	メンバー変数
	============*/
#pragma region メンバー変数
	// SRVヒープの大きさ(ディスクリプタの数)。足りなくなったら、ここを増やすだけでよい
	static constexpr uint32_t kSrvDescriptorCount = 256;

	//deviceを生成
	ComPtr<ID3D12Device> device_;
	ComPtr<IDXGIFactory7> dxgiFactory_;

	//初期値0でfenceを作る
	ComPtr<ID3D12Fence> fence_ = nullptr;
	UINT64 fenceValue_ = 0;
	HANDLE fenceEvent_ = nullptr;

	//コマンドキューを生成
	ComPtr<ID3D12CommandQueue> commandQueue_;
	//コマンドロケータを生成できる
	ComPtr<ID3D12CommandAllocator> commandAllocator_;
	//コマンドリストを作成
	ComPtr<ID3D12GraphicsCommandList> commandList_;

	//ロード専用のコマンドアロケータとコマンドリスト(描画とは別に持つ)
	ComPtr<ID3D12CommandAllocator> uploadCommandAllocator_;
	ComPtr<ID3D12GraphicsCommandList> uploadCommandList_;

	//スワップチェーンの生成
	ComPtr<IDXGISwapChain4> swapChain_;

	// RTV用ディスクリプタヒープ
	ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap_;
	//SRV用のヒープでディスクリプタの数は kSrvDescriptorCount。SRVはsheader内から触るものなので、ShaderVisibleはtrue
	ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
	// 次に配るSRVの番号(0番はImGuiが使うので、1から始める)
	uint32_t srvNextIndex_ = 1;

	// スワップチェーンのバックバッファ2枚
	std::array<ComPtr<ID3D12Resource>, 2> swapChainResources_;

	// バックバッファ2枚に対応するRTVハンドル
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[2]{};

	// 深度ステンシルバッファ
	ComPtr<ID3D12Resource> depthStencilResource_;
	// 深度ステンシルビュー用のディスクリプタヒープ
	ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;

	// デスクリプタ1個分のサイズ(Initializerで取得して保存する)
	uint32_t descriptorSizeSRV_ = 0;
	uint32_t descriptorSizeRTV_ = 0;
	uint32_t descriptorSizeDSV_ = 0;

	// ビューポート矩形(描画結果をウィンドウのどこに表示するか)
	D3D12_VIEWPORT viewport_{};
	// シザリング矩形(この範囲の外側は描画しない)
	D3D12_RECT scissorRect_{};

	// DXC(シェーダーコンパイラ)
	ComPtr<IDxcUtils> dxcUtils_;
	ComPtr<IDxcCompiler3> dxcCompiler_;
	// 現時点ではincludeしないが、includeに対応するための設定を行っておく
	ComPtr<IDxcIncludeHandler> includeHandler_;

};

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
	// width / height は、描画する画面(バックバッファ)のサイズ。ウィンドウの情報は、呼び出し側(Engine)が渡す
	void Initialize(const HWND& hwnd, int32_t width, int32_t height);

	//描画処理前
	void PreDraw(); // 青バック・バリア・RTVセット
	//描画処理後
	void PostDraw();   // バリア・Execute・Present・GPU待ち

	// 描き先を、画面(バックバッファ)にする。RTV・DSV・ビューポート・シザリングを、まとめて設定する
	// PreDrawが使う。RenderTextureに描き終わったあと(RenderTexture::End)に、画面へ戻すのにも使う
	void BindBackBuffer();

	void ExecuteCommandList();//コマンドリストの内容を確定させてGPUに実行させる

	//ロード専用コマンドリストを実行してGPUの完了を待つ(描画用コマンドリストには影響しない)
	void ExecuteUploadCommandList();

	void WaitForGPU();//GPUが仕事を終えるのを待つ

	// フェンスの値を読む窓口(SrvManagerの遅延Freeが使う。読むだけで、書き換えはできない)
	UINT64 GetCompletedFenceValue() const;// GPUが、ここまで終わらせたという値
	UINT64 GetNextFenceValue() const;     // 次にWaitForGPUが打つSignalの値

	const ComPtr<ID3D12GraphicsCommandList> GetCommandList() const;

	//ロード専用コマンドリストを渡す(テクスチャ転送用)
	const ComPtr<ID3D12GraphicsCommandList> GetUploadCommandList() const;

	//device渡す
	const ComPtr<ID3D12Device> GetDevice() const;

	//コマンドキューを渡す(ImGuiのテクスチャ転送用)
	const ComPtr<ID3D12CommandQueue> GetCommandQueue() const;

	// バックバッファ(スワップチェーンのリソース)の数を渡す
	size_t GetSwapChainResourcesNum() const {
		return swapChainResources_.size();
	}

	// 描画する画面(バックバッファ)のサイズ。CameraのアスペクトやSpriteの投影行列は、ここから取る
	int32_t GetWidth() const {
		return width_;
	}
	int32_t GetHeight() const {
		return height_;
	}

	// 画面(RTV)と深度(DSV)のフォーマット。ImGuiなど、外からも同じ値を使うために1か所にまとめる
	static constexpr DXGI_FORMAT kRtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	static constexpr DXGI_FORMAT kDsvFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	ComPtr<ID3D12Resource> CreateBufferResource(size_t sizeInBytes);

	// 深度バッファ(DepthStencil)を、指定の大きさで作る。画面用と、RenderTexture用の両方が使う
	ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(int32_t width, int32_t height);

	//DescriptorHeap作成関数(SRVヒープはSrvManagerが、これを使って作る)
	ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
		D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

	// シェーダーをコンパイルする(旧 DXCManager::CompileShader)
	ComPtr<IDxcBlob> CompileShader(
		const std::wstring& filePath,
		const wchar_t* profile);

private:

	DirectXCommon(const DirectXCommon&) = delete;
	DirectXCommon& operator=(const DirectXCommon&) = delete;
	static std::unique_ptr<DirectXCommon> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class DirectXCommon;
	};
	explicit DirectXCommon(ConstructorKey);

private:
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

	// スワップチェーンのバックバッファ2枚
	std::array<ComPtr<ID3D12Resource>, 2> swapChainResources_;

	// バックバッファ2枚に対応するRTVハンドル
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[2]{};

	// 深度ステンシルバッファ
	ComPtr<ID3D12Resource> depthStencilResource_;
	// 深度ステンシルビュー用のディスクリプタヒープ
	ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;

	// デスクリプタ1個分のサイズ(Initializerで取得して保存する)
	uint32_t descriptorSizeRTV_ = 0;
	uint32_t descriptorSizeDSV_ = 0;

	// 描画する画面のサイズ(Initializeで受け取る。スワップチェーン・深度バッファ・ビューポートの基準)
	int32_t width_ = 0;
	int32_t height_ = 0;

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

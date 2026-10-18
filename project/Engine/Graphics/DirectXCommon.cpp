#include"DirectXCommon.h"
#include <format>
#include "Base/Logger.h"
#include "Base/StringUtility.h"
#include"Base/WinApp.h"
#include"DebugLayer.h"
#include <imgui/imgui.h>
#include <imgui/imgui_impl_dx12.h>
#include <cassert>


std::unique_ptr<DirectXCommon> DirectXCommon::sInstance_ = nullptr;

DirectXCommon* DirectXCommon::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<DirectXCommon>(new DirectXCommon());
	}
	return sInstance_.get();
}

void DirectXCommon::Terminate() {
	sInstance_.reset();
}

//コンストラクタ
DirectXCommon::DirectXCommon() {
	//デバックレイヤー
	Enable();
	// DirectX初期化
	InitializeDevice();
	//初期化完了
	Logger::Log("Complete create D3D12Device\n");
	//device確認
	EnableBreakOnError(device_.Get());
}

//デストラクタ
DirectXCommon::~DirectXCommon() {

	// 1. まずGPUの完了を待つ（動いている最中に消すとクラッシュします）
	WaitForGPU();

	// 2. 同期系（ComPtrで管理していないものだけ手動で解放）
	if (fenceEvent_) {
		CloseHandle(fenceEvent_);
	}


	// ComPtrで管理しているものはすべて自動で解放されるので何もしない
}

//DirectXの細かい設定
void DirectXCommon::Initialize(const HWND& hwnd) {
	// デスクリプタ1個分のサイズを取得しておく
	descriptorSizeSRV_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	descriptorSizeRTV_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	descriptorSizeDSV_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

	// コマンド関連の生成
	InitializeCommand();

	// スワップチェーンの生成
	InitializeSwapChain(hwnd);

	// 深度バッファの生成
	InitializeDepthBuffer();

	// 各種デスクリプタヒープの生成
	InitializeDescriptorHeaps();

	// レンダーターゲットビューの初期化
	InitializeRenderTargetView();

	// 深度ステンシルビューの初期化
	InitializeDepthStencilView();

	// フェンスの生成
	InitializeFence();

	// ビューポート矩形の初期化
	InitializeViewport();

	// シザリング矩形の初期化
	InitializeScissorRect();

	// DXCコンパイラの生成
	InitializeDXCCompiler();

	if (device_) {
		OutputDebugStringA("Device取得成功\n");
	}

}

//デバイスの初期化
void DirectXCommon::InitializeDevice() {
	/*=====================
	DXGIファクトリーの生成
	======================*/
	//HRESULTはWindows系のエラーコードであり、
	//関数成功したかどうかをSUCCEEDEDマクロで判定できる
	HRESULT hr = CreateDXGIFactory(IID_PPV_ARGS(&dxgiFactory_));
	//初期化の根本的な部分でエラーが出た場合はプログラムが間違っているのか、どうにも
	//できない状態なので,assertで止める
	assert(SUCCEEDED(hr));

	/*=========================
	使用するアダプタ(GPU)を決定する
	=========================*/
	//使用するアダプタ用の変数。
	::ComPtr<IDXGIAdapter4> useAdapter;
	//良い順にアダプタをを頼む
	for (UINT i = 0; dxgiFactory_->EnumAdapterByGpuPreference(i,
		DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&useAdapter)) !=
		DXGI_ERROR_NOT_FOUND; ++i) {
		//アダプターの情報を取得する
		DXGI_ADAPTER_DESC3 adapterDesc{};
		hr = useAdapter->GetDesc3(&adapterDesc);
		assert(SUCCEEDED(hr));//取得できないのは一大事
		//ソフトウェアアダプタでなければ採用
		if (!(adapterDesc.Flags & DXGI_ADAPTER_FLAG3_SOFTWARE)) {
			//採用したアダプタの情報をログに出力。wstringの方なので注意
			Logger::Log(StringUtility::ConvertString(std::format(L"Use Adapter:{}\n", adapterDesc.Description)));
			break;
		}

		//ソフトウェアアダプタの場合は見えなかったことにする
		useAdapter = nullptr;
	}
	//適切なアダプタが見つからなかったので起動できない
	assert(useAdapter != nullptr);

	/*===============
	D3D12Deviceの生成
	================*/
	//技能レベルとログ出力用の文字列
	D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_12_2,
		D3D_FEATURE_LEVEL_12_1,
		D3D_FEATURE_LEVEL_12_0,
	};
	const char* featureLevelStrings[] = {
		"12.2",
		"12.1",
		"12.0"
	};
	//高い順に生成できるか試していく
	for (size_t i = 0; i < _countof(featureLevels); ++i) {
		//採用したアダプタでデバイスを生成
		hr = D3D12CreateDevice(useAdapter.Get(), featureLevels[i], IID_PPV_ARGS(&device_));
		//指定した機能レベルでデバイスが生成できたかを確認
		if (SUCCEEDED(hr)) {
			//生成できたのでログ出力を行ってループを抜ける
			Logger::Log(std::format("Featurelevel :{}\n", featureLevelStrings[i]));
			break;
		}
	}

	//デバイス生成が上手くいかなかったので起動できない
	assert(device_ != nullptr);
	Logger::Log("Complete create D3D12Device!!!\n");//初期化完了のログを出力

}

//コマンド関連の生成(キュー・アロケータ・リスト)
void DirectXCommon::InitializeCommand() {
	HRESULT hr;
	D3D12_COMMAND_QUEUE_DESC commandQueueDesc{};

	// commandQueueDescに設定した内容をもとに作成し、
	// 作成したCommandQueueをcommandQueueに受け取る。
	hr = device_->CreateCommandQueue(
		&commandQueueDesc,
		IID_PPV_ARGS(&commandQueue_)
	);
	assert(SUCCEEDED(hr));

	//コマンドロケータを生成できる
	hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator_));
	assert(SUCCEEDED(hr));

	//コマンドリストを作成
	hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator_.Get(), nullptr,
		IID_PPV_ARGS(&commandList_));
	assert(SUCCEEDED(hr));

	//ロード専用のコマンドアロケータとコマンドリストを作成
	hr = device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&uploadCommandAllocator_));
	assert(SUCCEEDED(hr));

	hr = device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, uploadCommandAllocator_.Get(), nullptr,
		IID_PPV_ARGS(&uploadCommandList_));
	assert(SUCCEEDED(hr));
}

//スワップチェーンの生成
void DirectXCommon::InitializeSwapChain(const HWND& hwnd) {
	HRESULT hr;
	//スワップチェーンを生成する

	DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};
	swapChainDesc.Width = WinApp::GetInstance()->GetClientWidth();  //画面の幅
	swapChainDesc.Height = WinApp::GetInstance()->GetClientHeight(); //画面の高さ
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; //色の形式
	swapChainDesc.SampleDesc.Count = 1;//マルチサンプルしない
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;//描画のターゲットとして利用する
	swapChainDesc.BufferCount = 2;//ダブルバッファ
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;//モニターに写したら、中身を廃棄
	//コマンドキュー、ウィンドウハンドル,設定を渡して生成する
	hr = dxgiFactory_->CreateSwapChainForHwnd(commandQueue_.Get(), hwnd, &swapChainDesc, nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain_.GetAddressOf()));
	assert(SUCCEEDED(hr));
}

//深度バッファの生成
void DirectXCommon::InitializeDepthBuffer() {
	// DepthStencilResourceを作る
	depthStencilResource_ = CreateDepthStencilTextureResource(WinApp::GetInstance()->GetClientWidth(), WinApp::GetInstance()->GetClientHeight());
}

//各種デスクリプタヒープの生成
void DirectXCommon::InitializeDescriptorHeaps() {
	// RTV用(ダブルバッファなので2個。Shaderからは触らないのでShaderVisibleはfalse)
	rtvDescriptorHeap_ = CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 2, false);

	// SRV用(kSrvDescriptorCount個。SRVはShader内から触るものなので、ShaderVisibleはtrue)
	srvDescriptorHeap_ = CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kSrvDescriptorCount, true);

	// DSV用(1個。DSVはShader内で触る物ではないのでShaderVisibleはfalse)
	dsvDescriptorHeap_ = CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1, false);
}

//レンダーターゲットビューの初期化
void DirectXCommon::InitializeRenderTargetView() {
	HRESULT hr;

	//SwapChainからResourceを引っ張ってくる
	hr = swapChain_->GetBuffer(0, IID_PPV_ARGS(&swapChainResources_[0]));
	assert(SUCCEEDED(hr));
	hr = swapChain_->GetBuffer(1, IID_PPV_ARGS(&swapChainResources_[1]));
	assert(SUCCEEDED(hr));

	//RTVの設定
	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; //出力結果をSRGBに変換して書き込む
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D; //2dテクスチャとして書き込む
	//まず１つ目を作る。１つ目は最初のところに作る。作る場所をこちらで指定してあげる必要がある。
	rtvHandles_[0] = GetRTVCPUDescriptorHandle(0);
	device_->CreateRenderTargetView(swapChainResources_[0].Get(), &rtvDesc, rtvHandles_[0]);
	rtvHandles_[1] = GetRTVCPUDescriptorHandle(1);
	//2つ目を作る
	device_->CreateRenderTargetView(swapChainResources_[1].Get(), &rtvDesc, rtvHandles_[1]);
}

//深度ステンシルビューの初期化
void DirectXCommon::InitializeDepthStencilView() {
	// DSVの設定
	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;//FormatはResourceと合わせる
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;//2dTexture

	// DSVHeapの先頭にDSVを作る
	device_->CreateDepthStencilView(
		depthStencilResource_.Get(), &dsvDesc, GetDSVCPUDescriptorHandle(0));
}

//フェンスの生成
void DirectXCommon::InitializeFence() {
	HRESULT hr;

	fenceValue_ = 0;

	hr = device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_));
	assert(SUCCEEDED(hr));

	//FenceのSignalを持つためのイベントを作成する
	fenceEvent_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	assert(fenceEvent_ != nullptr);
}

//DescriptorHeap作成関数
void DirectXCommon::PreDraw() {

	// 「今」書き込むべきバッファの番号を取得（これは毎フレーム必要）
	UINT backBufferIndex = swapChain_->GetCurrentBackBufferIndex();

#pragma region PRESENT から RENDER_TARGET
	D3D12_RESOURCE_BARRIER barrier{};
	//今回のバリアはTransition
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	//Noneにしておく
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	//バリアを張る張る対象のリソース。現在のバックバッファに対して行う
	barrier.Transition.pResource = swapChainResources_[backBufferIndex].Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	//遷移前(現在)のResourceState
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	//遷移後のResourceState
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	//TransitionBarrierを張る
	commandList_->ResourceBarrier(1, &barrier);

#pragma endregion

	// 描画先のRTVとDSVを設定する
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = GetDSVCPUDescriptorHandle(0);

	commandList_->OMSetRenderTargets(
		1,&rtvHandles_[backBufferIndex],false,&dsvHandle);


	//指定した色で画面全体をクリアにする
	float clearColor[] = { 0.1f,0.25f,0.5f,1.0f };
	commandList_->ClearRenderTargetView(
		rtvHandles_[backBufferIndex],clearColor,0,nullptr);

	//指定した深度で画面全体をクリアにする
	commandList_->ClearDepthStencilView(
		dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	// SRVヒープはBeginFrameで一度だけ設定すればO
	ID3D12DescriptorHeap* descriptorHeaps[] = { srvDescriptorHeap_.Get()};
	commandList_->SetDescriptorHeaps(1, descriptorHeaps);

	// ビューポートとシザリング矩形を設定する(毎フレームの最初に1回)
	commandList_->RSSetViewports(1, &viewport_);
	commandList_->RSSetScissorRects(1, &scissorRect_);
}


//描画の終了処理
void DirectXCommon::PostDraw() {
	HRESULT hr;
	UINT backBufferIndex = swapChain_->GetCurrentBackBufferIndex();

#ifdef USE_IMGUI
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList_.Get());
#endif

#pragma region  RENDER_TARGET から PRESENT
	//画面に書く処理は終わり、画面に映すので状態を遷移
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = swapChainResources_[backBufferIndex].Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	//TransitionBarrierを張る
	commandList_->ResourceBarrier(1, &barrier);
#pragma endregion


	//コマンドの内容を確定させる。すべてのコマンドを詰んでからCloseする
	hr = commandList_->Close();
	assert(SUCCEEDED(hr));

	//GPUにコマンドリストの実行を行わせる
	ID3D12CommandList* commandLists[] = { commandList_.Get()};

	commandQueue_->ExecuteCommandLists(1, commandLists);

	//GPUとOSに画面の交換を行うように指示する
	swapChain_->Present(1, 0);

	// GPU終了待ち
	WaitForGPU();

	//次のフレーム用のコマンドリストを準備
	hr = commandAllocator_->Reset();
	assert(SUCCEEDED(hr));

	hr = commandList_->Reset(commandAllocator_.Get(), nullptr);
	assert(SUCCEEDED(hr));

}

//コマンドリストの内容を確定させてGPUに実行させる
void DirectXCommon::ExecuteCommandList() {

	commandList_->Close();
	ID3D12CommandList* commandLists[] = { commandList_.Get()};
	commandQueue_->ExecuteCommandLists(1, commandLists);
	WaitForGPU(); // 待つ
	commandAllocator_->Reset();
	commandList_->Reset(commandAllocator_.Get(), nullptr);
}

//ロード専用コマンドリストの内容をGPUに実行させ、完了を待つ
//描画用コマンドリストとは別物なので、フレームの途中で呼んでも描画には影響しない
void DirectXCommon::ExecuteUploadCommandList() {

	HRESULT hr = uploadCommandList_->Close();
	assert(SUCCEEDED(hr));

	ID3D12CommandList* commandLists[] = { uploadCommandList_.Get() };
	commandQueue_->ExecuteCommandLists(1, commandLists);
	WaitForGPU(); // 転送が終わるまで待つ

	//次のロードに備えて、アロケータとリストを初期状態に戻す
	hr = uploadCommandAllocator_->Reset();
	assert(SUCCEEDED(hr));
	hr = uploadCommandList_->Reset(uploadCommandAllocator_.Get(), nullptr);
	assert(SUCCEEDED(hr));
}

//GPU待ち処理
void DirectXCommon::WaitForGPU() {
	//fenceの値を更新
	fenceValue_++;
	//GPUがここまでたどり着いたとき、Fenceの値を指定した値に代入するようにsignalを送る
	commandQueue_->Signal(fence_.Get(), fenceValue_);

	//fenceの値が指定したSignal値にたどり着いているかを確認する
	//GetCompletedValueの初期値はFence作成時に渡した初期値
	if (fence_->GetCompletedValue() < fenceValue_) {

		//指定したsignalにたどり着いていないので、たどり着くまで待つようにイベントを設定する
		fence_->SetEventOnCompletion(fenceValue_, fenceEvent_);
		//イベントを待つ
		WaitForSingleObject(fenceEvent_, INFINITE);
	}
}

//SRVヒープの空き番号を1つ確保して返す
uint32_t DirectXCommon::AllocateSrvIndex() {
	// ヒープの大きさを超えたら、ここで止める(超えると、メモリの外に書いてしまうため)
	assert(srvNextIndex_ < kSrvDescriptorCount && "SRVヒープが一杯です。kSrvDescriptorCountを増やしてください");
	return srvNextIndex_++;
}

//================================================================
//Get関数

const ::ComPtr<ID3D12Device> DirectXCommon::GetDevice() const {
	return device_;
}


const ::ComPtr<ID3D12DescriptorHeap>DirectXCommon::GetSrvDescriptorHeap() const {
	return srvDescriptorHeap_;
}

const ::ComPtr<ID3D12GraphicsCommandList> DirectXCommon::GetCommandList() const {
	return commandList_;
}

const ::ComPtr<ID3D12GraphicsCommandList> DirectXCommon::GetUploadCommandList() const {
	return uploadCommandList_;
}


//==================================================================
//DescriptorHeap作成関数
::ComPtr<ID3D12DescriptorHeap> DirectXCommon::CreateDescriptorHeap(
	D3D12_DESCRIPTOR_HEAP_TYPE heapType,
	UINT numDescriptors,
	bool shaderVisible
) {
	::ComPtr<ID3D12DescriptorHeap> descriptorHeap;
	D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc = {};
	descriptorHeapDesc.Type = heapType;
	descriptorHeapDesc.NumDescriptors = numDescriptors;
	descriptorHeapDesc.Flags = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

	[[maybe_unused]] HRESULT hr = device_->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&descriptorHeap));
	assert(SUCCEEDED(hr));

	return descriptorHeap;
}

//==================================================================
//デスクリプタハンドル取得関数
D3D12_CPU_DESCRIPTOR_HANDLE DirectXCommon::GetCPUDescriptorHandle(
	const ::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = descriptorHeap->GetCPUDescriptorHandleForHeapStart();
	handleCPU.ptr += static_cast<SIZE_T>(descriptorSize) * index;
	return handleCPU;
}

D3D12_GPU_DESCRIPTOR_HANDLE DirectXCommon::GetGPUDescriptorHandle(
	const ::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index) {
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = descriptorHeap->GetGPUDescriptorHandleForHeapStart();
	handleGPU.ptr += static_cast<UINT64>(descriptorSize) * index;
	return handleGPU;
}

D3D12_CPU_DESCRIPTOR_HANDLE DirectXCommon::GetSRVCPUDescriptorHandle(uint32_t index) {
	assert(index < kSrvDescriptorCount);
	return GetCPUDescriptorHandle(srvDescriptorHeap_, descriptorSizeSRV_, index);
}

D3D12_GPU_DESCRIPTOR_HANDLE DirectXCommon::GetSRVGPUDescriptorHandle(uint32_t index) {
	assert(index < kSrvDescriptorCount);
	return GetGPUDescriptorHandle(srvDescriptorHeap_, descriptorSizeSRV_, index);
}

D3D12_CPU_DESCRIPTOR_HANDLE DirectXCommon::GetRTVCPUDescriptorHandle(uint32_t index) {
	return GetCPUDescriptorHandle(rtvDescriptorHeap_, descriptorSizeRTV_, index);
}

D3D12_CPU_DESCRIPTOR_HANDLE DirectXCommon::GetDSVCPUDescriptorHandle(uint32_t index) {
	return GetCPUDescriptorHandle(dsvDescriptorHeap_, descriptorSizeDSV_, index);
}

//==================================================================
//ビューポート矩形の初期化
void DirectXCommon::InitializeViewport() {
	//クライアント領域サイズと一緒にして画面全体に表示
	viewport_.Width = float(WinApp::GetInstance()->GetClientWidth());
	viewport_.Height = float(WinApp::GetInstance()->GetClientHeight());
	viewport_.TopLeftX = 0;
	viewport_.TopLeftY = 0;
	viewport_.MinDepth = 0.0f;
	viewport_.MaxDepth = 1.0f;
}

//==================================================================
//シザリング矩形の初期化
void DirectXCommon::InitializeScissorRect() {
	//基本的にビューポートと同じ形が構成されるようにする
	scissorRect_.left = 0;
	scissorRect_.right = LONG(WinApp::GetInstance()->GetClientWidth());
	scissorRect_.top = 0;
	scissorRect_.bottom = LONG(WinApp::GetInstance()->GetClientHeight());
}

//==================================================================
//DXCコンパイラの生成
void DirectXCommon::InitializeDXCCompiler() {
	HRESULT hr;

	// DXCユーティリティの生成
	hr = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&dxcUtils_));
	assert(SUCCEEDED(hr));

	// DXCコンパイラの生成
	hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&dxcCompiler_));
	assert(SUCCEEDED(hr));

	// デフォルトインクルードハンドラの生成
	hr = dxcUtils_->CreateDefaultIncludeHandler(&includeHandler_);
	assert(SUCCEEDED(hr));
}

//==================================================================
//シェーダーのコンパイル
ComPtr<IDxcBlob> DirectXCommon::CompileShader(
	//CompilerするShaderファイルへのパス
	const std::wstring& filePath,
	//Compilerに使用するProfile
	const wchar_t* profile
) {

	//1.hlslファイルを読み込む
	//これからシェーダーをコンパイルする旨をログに出す
	Logger::Log(StringUtility::ConvertString(std::format(L"Begin CompileShader, path:{},profile{}\n", filePath, profile)));
	//hlslファイルを読み込む
	ComPtr<IDxcBlobEncoding> shaderSource;

	HRESULT hr = dxcUtils_->LoadFile(filePath.c_str(), nullptr, &shaderSource);

	//読めなかったら止める
	assert(SUCCEEDED(hr));

	//読み込んだファイルの内容を設定する
	DxcBuffer shaderSourceBuffer;
	shaderSourceBuffer.Ptr = shaderSource->GetBufferPointer();
	shaderSourceBuffer.Size = shaderSource->GetBufferSize();
	shaderSourceBuffer.Encoding = DXC_CP_UTF8;//UTF8の文字コードであることを通知

	//2.Compileする
	LPCWSTR arguments[] = {
		filePath.c_str(),//コンパイル対象のhlslファイル名
		L"-E",L"main",//エントリーポイントの指定。基本的にmain以外にはしない
		L"-T",profile,//ShaderProfileの設定
		L"-Zi",L"-Qembed_debug", //デバック用の情報を埋め込む
		L"-Od",  //最適化を外しておく
		L"-Zpr", //メモリーアウトは最優先
	};

	//実際にShaderをコンパイルする
	ComPtr<IDxcResult> shaderResult;
	hr = dxcCompiler_->Compile(
		&shaderSourceBuffer, //読み込んだファイル
		arguments,           //コンパイルオプション
		_countof(arguments),//コンパイルオプションの数
		includeHandler_.Get(),    //includeを含んだ諸々
		IID_PPV_ARGS(&shaderResult)//コンパイルの結果
	);
	//コンパイルエラーではなくDXCが起動できない致命的な状況
	assert(SUCCEEDED(hr));

	//3.警告・エラーが出てないか確認する
	ComPtr<IDxcBlobUtf8> shaderError;
	shaderResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&shaderError), nullptr);
	if (shaderError != nullptr && shaderError->GetStringLength() != 0) {
		Logger::Log(shaderError->GetStringPointer());
		//警告・エラーダメゼッタイ
		assert(false);

	}

	//4.Compile結果を受け取って返す
	//コンパイル結果から実行用のバイナリ部分を取得
	ComPtr<IDxcBlob> shaderBlob;
	hr = shaderResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBlob), nullptr);
	assert(SUCCEEDED(hr));
	//成功したらLogを出す
	Logger::Log(StringUtility::ConvertString(std::format(L"Compile Succeeded, path:{},profile:{}\n", filePath, profile)));

	//実行用のバイナリを返却
	return shaderBlob;
}


//==================================================================
//バックバッファのリソースを作る関数
::ComPtr<ID3D12Resource> DirectXCommon::CreateDepthStencilTextureResource(int32_t width, int32_t height) {

	//生成するリソースの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = width;//Textureの幅
	resourceDesc.Height = height;//Textureの高さ
	resourceDesc.MipLevels = 1;//mipmapの数
	resourceDesc.DepthOrArraySize = 1;//奥行きor配列Textureの配列数
	resourceDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;//DepthStencilとして利用可能なフォーマット
	resourceDesc.SampleDesc.Count = 1;//サンプリングカウント　1固定
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;//Textureの次元数。普段使っているのは2次元
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;//DepthStencilとして使う通知

	// 利用するHeapの設定
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;//VRAM上に作る

	//深度値のクリア設定
	D3D12_CLEAR_VALUE depthClearValue{};
	depthClearValue.DepthStencil.Depth = 1.0f;//深度値は1.0fでクリア
	depthClearValue.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;//フォーマット。Resourceと合わせる。

	//Resourceの生成
	::ComPtr<ID3D12Resource> resource;
	[[maybe_unused]] HRESULT hr = device_->CreateCommittedResource(
		&heapProperties,//Heapの設定
		D3D12_HEAP_FLAG_NONE,//Heapの特殊な設定。特になし
		&resourceDesc,//Resourceの設定
		D3D12_RESOURCE_STATE_DEPTH_WRITE,//深度地を書き込む状態にしておく
		&depthClearValue,//Clearの最適地
		IID_PPV_ARGS(&resource));//作成するResourceポインタへのポインタ
	assert(SUCCEEDED(hr));

	return resource;
}

ComPtr<ID3D12Resource>  DirectXCommon::CreateBufferResource(size_t sizeInBytes) {
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;

	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = DXGI_FORMAT_UNKNOWN;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	::ComPtr<ID3D12Resource> resource;
	[[maybe_unused]] HRESULT hr = device_->CreateCommittedResource(
		&uploadHeapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&resource)
	);
	assert(SUCCEEDED(hr));

	resource->SetName(L"GenericBuffer");
	return resource;
}
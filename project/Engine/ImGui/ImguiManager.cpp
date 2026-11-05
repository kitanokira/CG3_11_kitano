#include "ImguiManager.h"
#include "Base/WinApp.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/SrvManager.h"

void ImguiManager::Initialize(WinApp* winApp, [[maybe_unused]] DirectXCommon* dxCommon) {
#ifdef USE_IMGUI

	dxCommon_ = dxCommon;

    //// ImGuiのコンテキストを生成する
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    //// スタイルを設定する
    ImGui::StyleColorsDark();

    // Win32用の初期化(ウィンドウハンドルを渡す)
    ImGui_ImplWin32_Init(winApp->GetHwnd());

    // DirectX12用の初期化情報を設定する
    ImGui_ImplDX12_InitInfo initInfo = {};
    initInfo.Device = dxCommon->GetDevice().Get();
    initInfo.CommandQueue = dxCommon->GetCommandQueue().Get();
    initInfo.NumFramesInFlight = static_cast<int>(dxCommon->GetSwapChainResourcesNum());
    initInfo.RTVFormat = DirectXCommon::kRtvFormat;
    initInfo.DSVFormat = DirectXCommon::kDsvFormat;
    initInfo.SrvDescriptorHeap = SrvManager::GetInstance()->GetDescriptorHeap();

	// SRVの確保用関数:ImGuiが「席がほしい」と言ったら、SrvManagerから確保して、ハンドルを返す
	initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo*,
		D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle) {
			SrvManager* srvManager = SrvManager::GetInstance();
			const uint32_t index = srvManager->Allocate();
			*outCpuHandle = srvManager->GetCPUDescriptorHandle(index);
			*outGpuHandle = srvManager->GetGPUDescriptorHandle(index);
		};

	// SRVの解放用関数:ImGuiが「席を返す」と言ったら、SrvManagerに返す(ハンドルから番号を逆算する)
	initInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo*,
		D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle) {
			SrvManager::GetInstance()->Free(gpuHandle);
		};

	// DirectX12用の初期化を行う
	ImGui_ImplDX12_Init(&initInfo);

#endif
}

void ImguiManager::Begin() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

#endif
}

void ImguiManager::End() {
#ifdef USE_IMGUI
	// 描画前準備(ImGui内部の表示物を、表示データとしてまとめる)
	ImGui::Render();
#endif
}

void ImguiManager::Draw() {
#ifdef USE_IMGUI
	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList().Get();

	// ImGui_ImplDX12_Initで渡したデスクリプタヒープを、セットしておく必要がある
	ID3D12DescriptorHeap* ppHeaps[] = { SrvManager::GetInstance()->GetDescriptorHeap() };
	commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);

	// 描画コマンドを発行
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif
}

void ImguiManager::Finalize() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
#endif
}
#pragma once
#include <windows.h>
#include <d3d12.h>

// ImGuiを使いたい箇所では、このヘッダーをincludeする(USE_IMGUIのときだけ、ImGuiの各ヘッダーも入る)
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#include <imgui/imgui_impl_dx12.h>
#include <imgui/imgui_impl_win32.h>
#endif

class WinApp;
class DirectXCommon;

/// <summary>
/// ImGuiの管理(USE_IMGUIが無い構成では、全関数が何もしない)
/// </summary>
class ImguiManager
{
public:
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon);
	/// <summary>ImGui受付開始(毎フレームの最初)</summary>
	void Begin();
	/// <summary>ImGui受付終了(表示データをまとめる)</summary>
	void End();
	/// <summary>画面への描画(GPUコマンドを積む)</summary>
	void Draw();
	void Finalize();

private:
	DirectXCommon* dxCommon_ = nullptr;
};
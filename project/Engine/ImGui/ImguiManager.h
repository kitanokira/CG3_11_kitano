#pragma once
#include <windows.h>
#include <d3d12.h>

#ifdef USE_IMGUI
#include <imgui/imgui.h>
#include <imgui/imgui_impl_dx12.h>
#include <imgui/imgui_impl_win32.h>

// 前方宣言(ヘッダーに重いincludeを書かないため)
class WinApp;
class DirectXCommon;

/// <summary>
/// ImGuiの管理(初期化・フレーム開始・終了)
/// </summary>
class ImguiManager
{
public:
	/// <summary>
	/// 初期化(WinAppとDirectXCommonが初期化された後、SrvManagerが初期化された後に呼ぶ)
	/// </summary>
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon);

	/// <summary>
	/// フレーム開始(毎フレームの最初に呼ぶ)
	/// </summary>
	void Begin();

	/// <summary>
	/// 終了処理(SrvManagerより先に呼ぶ)
	/// </summary>
	void Finalize();
};
#endif
#pragma once
#include <windows.h>
#include <d3d12.h>

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"

void InitializeImGui(
    HWND hwnd,
    ID3D12Device* device,
    int bufferCount,
    DXGI_FORMAT rtvFormat,
    ID3D12DescriptorHeap* srvDescriptorHeap
);

void FrameStartImGui();

void FinalizeImGui();
#endif
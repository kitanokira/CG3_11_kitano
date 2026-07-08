#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <cassert>
#include"ComPtr.h"

namespace DX12Util {
    // バッファリソースを作成する共通関数
    ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);
}
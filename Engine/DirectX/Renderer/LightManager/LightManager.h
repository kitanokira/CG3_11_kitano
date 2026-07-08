#pragma once
#include <d3d12.h>
#include"../../ComPtr.h"
#include"../../../Math/Transform.h"

class LightManager
{
public:

    void Initialize(ID3D12Device* device);

    void SetDirectionalLight(
        const Vector4& color,
        const Vector3& direction,
        float intensity);

    void Bind(ID3D12GraphicsCommandList* commandList);

private:

    DirectionalLight directionalLight_;

    ComPtr<ID3D12Resource> directionalLightResource_;

    DirectionalLight* directionalLightData_;
};
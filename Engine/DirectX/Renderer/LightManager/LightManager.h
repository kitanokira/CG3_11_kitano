#pragma once
#include <d3d12.h>
#include"../../ComPtr.h"
#include"../../../Math/Transform.h"
#include<memory>

class LightManager
{
public:
    static LightManager* GetInstance();
    static void Terminate();

    void Initialize(ID3D12Device* device);

    void SetDirectionalLight(
        const Vector4& color,
        const Vector3& direction,
        float intensity);

    /// <summary>
    /// カメラのワールド座標をセットする(Specular計算用、毎フレーム呼ぶ)
    /// </summary>
    void SetCameraWorldPosition(const Vector3& cameraWorldPosition);

    void Bind(ID3D12GraphicsCommandList* commandList);

private:

    LightManager(const LightManager&) = delete;
    LightManager& operator=(const LightManager&) = delete;

    static std::unique_ptr<LightManager> sInstance_;

    LightManager() = default;
    ~LightManager() = default;
    friend std::default_delete<LightManager>;

    DirectionalLight directionalLight_ = {};

    ComPtr<ID3D12Resource> directionalLightResource_;

    DirectionalLight* directionalLightData_ = {};
};
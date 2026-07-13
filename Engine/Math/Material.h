#pragma once
#include"Transform.h"
#include <d3d12.h>
#include <wrl.h>

enum class LightingMode {
    None,
    Lambert,
    HalfLambert,
};

// GPUに転送するデータ(PS用)
struct MaterialData {
    Vector4 color;
    int32_t lightingMode;
    float padding[3]; // 16byteアライメント調整
    Matrix4x4 uvTransform;
};

class Material {
public:
    Material() = default;
    ~Material() = default;

    /// <summary>
    /// 定数バッファの生成・Mapを行う(最初に1回だけ呼ぶ)
    /// </summary>
    void Initialize();

    void SetColor(const Vector4& color) {
        color_ = color;
        constMap_->color = color_;
    }
    void SetLightingMode(LightingMode mode) {
        lightingMode_ = mode;
    }
    void SetUVTransform(const Matrix4x4& uvTransform) {
        uvTransform_ = uvTransform;
        constMap_->uvTransform = uvTransform_;
    }

    void SetUVTransform(const Transform& uvTransform) {
        uvTransform_ = MakeAffineMatrix(uvTransform.scale, uvTransform.rotate, uvTransform.translate);
        constMap_->uvTransform = uvTransform_;
    }

    /// <summary>
    /// 保持しているデータを定数バッファに転送する(値を変えた後、Draw前に呼ぶ)
    /// </summary>
    void TransferData();

    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const {
        return constBuffer_->GetGPUVirtualAddress();
    }

private:
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    LightingMode lightingMode_ = LightingMode::HalfLambert;
    Matrix4x4 uvTransform_; // Initializeで単位行列にする

    Microsoft::WRL::ComPtr<ID3D12Resource> constBuffer_;
    MaterialData* constMap_ = nullptr;

    void CreateConstBuffer();
    void Map();

    Material(const Material&) = delete;
    Material& operator=(const Material&) = delete;
};
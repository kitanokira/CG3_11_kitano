#pragma once
#include"../../../Math/Transform.h"
#include"../../../WIndow/WinApp.h"
#include"../../ComPtr.h"
#include <d3d12.h>
#include <wrl.h>

// GPUに転送するデータ（view, projectionのみ）
struct ConstBufferDataCamera {
    Matrix4x4 view;
    Matrix4x4 projection;
};

// GPUに転送するデータ(カメラワールド座標のみ、PS用)
struct ConstBufferDataCameraForPS {
    Vector3 worldPosition;
    float padding;
};

class Camera {
public:
    Camera() = default;
    ~Camera() = default;

    /// <summary>
      /// 定数バッファの生成・Mapを行う(最初に1回だけ呼ぶ)
      /// </summary>
    void Initialize();

    /// <summary>
    /// 行列を更新する(毎フレーム呼ぶ)
    /// </summary>
    void Update();


    /// <summary>
    /// transform_からmatView/matProjectionを計算するだけ(CBへは転送しない)
    /// </summary>
    void UpdateMatrix();

    /// <summary>
    /// 現在のmatView/matProjectionをCBへ転送するだけ(デバッグカメラ等、外部で行列を直接セットした場合に使う)
    /// </summary>
    void TransferMatrix();

    // ゲッター
    const Matrix4x4& GetViewMatrix() const {
        return matView;
    }
    const Matrix4x4& GetProjectionMatrix() const {
        return matProjection;
    }
    Transform& GetTransform() {
        return transform_;
    }
    /// <summary>
    /// カメラのワールド座標を取得(Specular計算などに使う)
    /// </summary>
    const Vector3& GetWorldPosition() const {
        return transform_.translate;
    }

    /// <summary>
    /// CBVのGPU仮想アドレスを取得(Draw時にbindするため)
    /// </summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const {
        return constBuffer_->GetGPUVirtualAddress();
    }
    /// <summary>
    /// PS用CBVのGPU仮想アドレスを取得(Specular計算などで使う)
    /// </summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddressForPS() const {
        return constBufferForPS_->GetGPUVirtualAddress();
    }

    // ImGuiなどから直接いじれるように公開
    Transform transform_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,-10.0f} };
    float fovY_ = 0.45f;
    float aspectRatio_ = float(WinApp::GetInstance()->GetClientWidth()) / float(WinApp::GetInstance()->GetClientHeight());
    float nearZ_ = 0.1f;
    float farZ_ = 100.0f;

    // ビュー行列
    Matrix4x4 matView = {};
    // 射影行列
    Matrix4x4 matProjection = {};

private:
    // 定数バッファ本体(Upload Heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> constBuffer_;
    // Map済みポインタ(ここに書き込むとGPUに反映される)
    ConstBufferDataCamera* constMap_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> constBufferForPS_;
    ConstBufferDataCameraForPS* constMapForPS_ = nullptr;

    void CreateConstBuffer();
    void Map();
};
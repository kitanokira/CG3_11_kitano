#pragma once
#include"Math/Transform.h"
#include"Base/ComPtr.h"
#include"Render/Layer.h"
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

class RenderTexture;

class Camera {
public:
    Camera();
    // CameraManagerの登録から外す(登録したまま壊れて、ダングリングポインタが残らないように)
    ~Camera();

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

    /// <summary>
    /// カメラのワールド行列を外から決める(DebugCameraのように、transform_を使わずに向きを持つカメラ用)
    /// ビュー行列・射影行列・合成行列を、まとめて更新する(CBへの転送は、TransferMatrixで別に行う)
    /// </summary>
    void SetWorldMatrix(const Matrix4x4& worldMatrix);

    /// <summary>
    /// 近クリップ面(これより手前は描かない面)を、ワールドの平面に合わせて傾ける(平面反射用)
    /// 平面の表側だけが描かれ、裏側(水の下など)は GPU が自動で切り捨てる。射影行列の z の列だけを書き換えるので、物の見え方(位置・大きさ)は変わらない
    /// </summary>
    /// <param name="worldPlane">(法線x, 法線y, 法線z, -d)。平面の式 Dot(法線, 点) - d = 0。このカメラは、平面の裏側にいること</param>
    /// <remarks>次の SetWorldMatrix から効く(射影行列は、そのときに作り直すため)</remarks>
    void SetObliqueClipPlane(const Vector4& worldPlane);

    /// <summary>傾けるのをやめる(次の SetWorldMatrix から、普通の射影行列に戻る)</summary>
    void ClearObliqueClipPlane();

    // ゲッター
    const Matrix4x4& GetWorldMatrix() const {
        return matWorld_;
    }
    const Matrix4x4& GetViewMatrix() const {
        return matView;
    }
    const Matrix4x4& GetProjectionMatrix() const {
        return matProjection;
    }
    // ビュー行列 × 射影行列(Updateのたびに計算し直す)
    const Matrix4x4& GetViewProjectionMatrix() const {
        return matViewProjection_;
    }
    Transform& GetTransform() {
        return transform_;
    }
    const Vector3& GetRotate() const {
        return transform_.rotate;
    }
    const Vector3& GetTranslate() const {
        return transform_.translate;
    }

    // セッター(値は、次のUpdateで行列に反映される)
    void SetRotate(const Vector3& rotate) {
        transform_.rotate = rotate;
    }
    void SetTranslate(const Vector3& translate) {
        transform_.translate = translate;
    }
    void SetFovY(float fovY) {
        fovY_ = fovY;
    }
    void SetAspectRatio(float aspectRatio) {
        aspectRatio_ = aspectRatio;
    }
    void SetNearClip(float nearZ) {
        nearZ_ = nearZ;
    }
    void SetFarClip(float farZ) {
        farZ_ = farZ;
    }

    /// <summary>
    /// 描き先の RenderTexture を決める(nullptr で解除。Unity の Target Texture と同じ)
    /// 決めると、CameraManager に登録されたこのカメラの絵が、毎フレーム自動で、その画像に描かれる
    /// 縦横比も、画像に合わせる(次の Update で行列に反映される)
    /// </summary>
    /// <remarks>
    /// 持ち主ではない。RenderTexture が先に壊れる場合は、先に nullptr にすること
    /// 画面を映しているカメラ(アクティブカメラ)に付けても、描き先は無視される
    /// </remarks>
    void SetTargetTexture(RenderTexture* target);

    RenderTexture* GetTargetTexture() const {
        return targetTexture_;
    }

    /// <summary>このカメラが描くレイヤーを、足す / 外す / 確かめる(中身は cullingMask のビット操作)</summary>
    void ShowLayer(uint32_t layer) {
        cullingMask |= LayerBit(layer);
    }
    void HideLayer(uint32_t layer) {
        cullingMask &= ~LayerBit(layer);
    }
    //指定したレイヤーの物を描くかどうか 1なら書く,０なら書かない
    bool IsLayerVisible(uint32_t layer) const {
        return (cullingMask & LayerBit(layer)) != 0;
    }

    // 描いてよいレイヤーのビット(既定は全部 = 今までと同じ)。直接書き換えてもよい
    uint32_t cullingMask = kAllLayers;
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
    // 初期値はコンストラクタ(Camera.cpp)で画面サイズから計算する
    float aspectRatio_ = 1.0f;
    float nearZ_ = 0.1f;
    float farZ_ = 100.0f;

    // ビュー行列
    Matrix4x4 matView = {};
    // 射影行列
    Matrix4x4 matProjection = {};

private:
    // 描き先(nullptrなら、画面用のカメラ)。持ち主ではない
    RenderTexture* targetTexture_ = nullptr;

    // ワールド行列(transform_から計算した、カメラ自身の位置と向き)
    Matrix4x4 matWorld_ = {};
    // 合成行列(ビュー × 射影)
    Matrix4x4 matViewProjection_ = {};

    // 斜めの近クリップ面(useObliquePlane_ が true の間だけ使う)
    Vector4 obliquePlane_ = {};
    bool useObliquePlane_ = false;

    // 定数バッファ本体(Upload Heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> constBuffer_;
    // Map済みポインタ(ここに書き込むとGPUに反映される)
    ConstBufferDataCamera* constMap_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> constBufferForPS_;
    ConstBufferDataCameraForPS* constMapForPS_ = nullptr;

    void CreateConstBuffer();
    void Map();

    // 射影行列の z の列(3列目)を、obliquePlane_ に合わせて書き換える(SetWorldMatrix が、射影行列を作った直後に呼ぶ)
    void ApplyObliqueClip();
};
#pragma once
#include <d3d12.h>
#include <stdint.h>
#include <wrl.h>
#include"../../Math/Transform.h"

class Camera;

class Sphere
{
public:
	Sphere(ID3D12Device* device);
	~Sphere();

	void Update(const Transform& transform, const Camera& camera, const Transform& uvTransform, int index);

    void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
        textureHandle_ = textureHandle;
    }

    void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color, LightingMode lightingMode, int index);

    void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity);
  
private:
    //描画上限
	static constexpr int kMaxDrawCount = 128;
    void VertexResource(ID3D12Device* device);
    void WvpResource(ID3D12Device* device);
    void MaterialResource(ID3D12Device* device);
    void DirectionalLightResource(ID3D12Device* device);
    
    void IndexResource(ID3D12Device* device);
 
    //分割数
    static constexpr uint32_t kSubdivision = 16;
    static constexpr uint32_t kVertexCount = (kSubdivision + 1) * (kSubdivision + 1);
    static constexpr uint32_t kIndexCount = kSubdivision * kSubdivision * 6;

    //セットされたハンドルを覚えておく変数
    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

    // 頂点バッファ関連
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
   
    // メンバ変数追加
    Microsoft::WRL::ComPtr<ID3D12Resource>directionalLightResource_;
    DirectionalLight* directionalLightData_ = nullptr;
    // インデックスバッファ関連（追加）
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
    
    // WVP行列バッファ関連
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResources_[kMaxDrawCount];
    TransformationMatrix* wvpDatas_[kMaxDrawCount] = {};
    //マテリアル(色)バッファ関連
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResources_[kMaxDrawCount];
    Material* materialDatas_[kMaxDrawCount] = {};
};


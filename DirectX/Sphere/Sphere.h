#pragma once
#include <d3d12.h>
#include <stdint.h>
#include"../../Math/Transform.h"

class Sphere
{
public:
	Sphere(ID3D12Device* device);
	~Sphere();

	void Update(const Transform& transform, const Transform& cameraTransform);

    void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
        textureHandle_ = textureHandle;
    }

    void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color);

  
private:
    void VertexResource(ID3D12Device* device);
    void WvpResource(ID3D12Device* device);
    void MaterialResource(ID3D12Device* device);
 
    //分割数
    static constexpr uint32_t kSubdivision = 16;
    static constexpr uint32_t kVertexCount = kSubdivision * kSubdivision * 6;

    //セットされたハンドルを覚えておく変数
    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

    ID3D12Resource* vertexResource_ = nullptr;
    ID3D12Resource* wvpResource_ = nullptr;
    ID3D12Resource* materialResource_ = nullptr;

    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    Matrix4x4* wvpData_ = nullptr;
    Vector4* materialData_ = nullptr;
};


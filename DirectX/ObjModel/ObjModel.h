#pragma once
#include <d3d12.h>
#include <string>
#include "../../Math/Transform.h"
#include "../../ObjLoader.h"
#include "../TextureManager/TextureManager.h"

class ObjModel
{
public:
	ObjModel(ID3D12Device* device, const std::string& directoryPath, const std::string& filename);
	~ObjModel();
	void Update(const Transform& transform, const Transform& cameraTransform, int index);

	void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
		textureHandle_ = textureHandle;
	}

	void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color, int index);

private:
	static constexpr int kMaxDrawCount = 128;

	void VertexResource(ID3D12Device* device);
	void WvpResource(ID3D12Device* device);
	void MaterialResource(ID3D12Device* device);

	// OBJから読んだデータ
	ModelData modelData_;
	uint32_t vertexCount_ = 0;

	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

	// 頂点バッファ関連
	ID3D12Resource* vertexResource_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// WVP行列バッファ関連
	ID3D12Resource* wvpResources_[kMaxDrawCount] = {};
	TransformationMatrix* wvpDatas_[kMaxDrawCount] = {};

	// マテリアルバッファ関連
	ID3D12Resource* materialResources_[kMaxDrawCount] = {};
	Material* materialDatas_[kMaxDrawCount] = {};

};


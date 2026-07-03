#pragma once
#include <d3d12.h>
#include <string>
#include <wrl.h> 
#include "../../Math/Transform.h"
#include"../../ObjLoader.h"
//#include "../TextureManager/TextureManager.h"

class ObjModel
{
public:
	ObjModel(ID3D12Device* device, const std::string& directoryPath, const std::string& filename);
	~ObjModel();

	// TransformとカメラだけでDrawできる形に
	void Draw(ID3D12GraphicsCommandList* commandList, const Transform& transform, const Transform& cameraTransform, const Vector4& color, int index);

	std::string GetTextureName() const {
		return textureName_;
	}

	void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
		textureHandle_ = textureHandle;
	}

	void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity);

private:
	static constexpr int kMaxDrawCount = 128;

	void Update(const Transform& transform, const Transform& cameraTransform, int index);

	void VertexResource(ID3D12Device* device);
	void WvpResource(ID3D12Device* device);
	void MaterialResource(ID3D12Device* device);

	// OBJから読んだデータ
	ModelData modelData_;
	uint32_t vertexCount_ = 0;
	std::string textureName_;

	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

	void DirectionalLightResource(ID3D12Device* device);

	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLight* directionalLightData_ = nullptr;

	// 頂点バッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// WVP行列バッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResources_[kMaxDrawCount];
	TransformationMatrix* wvpDatas_[kMaxDrawCount] = {};

	// マテリアルバッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResources_[kMaxDrawCount];
	Material* materialDatas_[kMaxDrawCount] = {};

};


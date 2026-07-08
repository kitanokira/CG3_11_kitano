#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <dxcapi.h>
#include <wrl.h>   
#include"../../Math/Transform.h"

#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dxcompiler.lib")


class DXCManager;//前方宣言
class Camera;

class Triangle
{
public:
	Triangle(ID3D12Device* device);
	~Triangle();

	//3D三角形の更新（行列計算などはクラス内でやってもらう）
	void Update(const Transform& transform, const Camera& camera, const Transform& uvTransform, int index);

	//三角形の描画
	void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color, LightingMode lightingMode, int index);

	void SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle);

	void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity) {
		directionalLightData_->color = color;
		directionalLightData_->direction = direction;
		directionalLightData_->intensity = intensity;
	}

private:
	//描画上限
	static constexpr int kMaxDrawCount = 128;

	void VertexResource(
		ID3D12Device* device
	);

	void WvpResource(
		ID3D12Device* device
	);

	void DirectionalLightResource(
		ID3D12Device* device
	);

	void MaterialResource(ID3D12Device* device);

	//vertexResource作成関数
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);


	/*==========
	メンバー変数
	============*/
	Microsoft::WRL::ComPtr<IDxcBlob> vertexShaderBlob_;
	Microsoft::WRL::ComPtr<IDxcBlob> pixelShaderBlob_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ = {};

	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLight* directionalLightData_ = {};

	// CBufferを配列にする
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResources_[kMaxDrawCount];
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResources_[kMaxDrawCount];
	TransformationMatrix* wvpDatas_[kMaxDrawCount] = {};
	Material* materialDatas_[kMaxDrawCount] = {};

	// 今フレーム何個目か
	int drawIndex_ = 0;

	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU_{};

};


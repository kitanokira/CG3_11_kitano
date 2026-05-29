#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <dxcapi.h>
#include"../../Math/Transform.h"

#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dxcompiler.lib")

struct VertexData {
	Vector4 position;
	Vector2 texcoord;
};

class DXCManager;//前方宣言

class Triangle
{
public:
	Triangle(ID3D12Device* device,
		DXCManager* dxcManager);
	~Triangle();

	//3D三角形の更新（行列計算などはクラス内でやってもらう）
	void Update(const Transform& transform, const  Transform& cameraTransform);

	// スプライトの更新
	void UpdateSprite();

	//三角形の描画
	void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color);

	void SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle);

	Transform& GetSpriteTransform() {
		return transformSprite_;
	}
private:
	void PipelineState(
		ID3D12Device* device,
		DXCManager* dxcManager
	);

	void VertexResource(
		ID3D12Device* device
	);

	void WvpResource(
		ID3D12Device* device
	);

	void MaterialResource(ID3D12Device* device);

	void SpriteResource(ID3D12Device* device);

	//vertexResource作成関数
	ID3D12Resource* CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);

	//終了時のコマンド
	void finalize();

	/*==========
	メンバー変数
	============*/
	ID3D12RootSignature* rootSignature_ = nullptr;
	ID3D12PipelineState* graphicsPipelineState_ = nullptr;

	IDxcBlob* vertexShaderBlob_ = nullptr;
	IDxcBlob* pixelShaderBlob_ = nullptr;

	ID3D12Resource* vertexResource_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ = {};

	D3D12_VIEWPORT viewport_{};
	D3D12_RECT scissorRect_{};

	ID3D12Resource* materialResource_ = nullptr;
	ID3D12Resource* wvpResource_ = nullptr;
	Matrix4x4* wvpData_ = nullptr;
	Vector4* materialData_ = nullptr;

	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU_{};

	//================================
	//スプライト表示用
	ID3D12Resource* vertexResourceSprite_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferViewSprite_ = {};
	ID3D12Resource* transformationMatrixResourceSprite_; // スプライト用の箱
	Matrix4x4* transformationMatrixDataSprite_;          // 書き込み用アドレス
	Transform transformSprite_ = {};

};


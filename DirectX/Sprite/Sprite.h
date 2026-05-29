#pragma once
#include <d3d12.h>
#include "../../Math/Transform.h"

class Sprite
{
public:
	Sprite(ID3D12Device* device);
	~Sprite();

	// 更新処理
	void Update(const Transform& transform);

	// 描画処理
	void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color);

	void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
		textureHandle_ = textureHandle;
	}

private:
	void VertexResource(ID3D12Device* device);//VertexResource作成関数
	void TransformationMatrixResource(ID3D12Device* device);//トランスフォーム作成関数
	void MaterialResource(ID3D12Device* device); //マテリアル作成関数

	//追加：セットされたハンドルを覚えておく変数
	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

	// 頂点バッファ関連
	ID3D12Resource* vertexResource_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// WVP行列バッファ関連
	ID3D12Resource* transformationMatrixResource_ = nullptr;
	Matrix4x4* transformationMatrixData_ = nullptr;

	//マテリアル(色)バッファ関連
	ID3D12Resource* materialResource_ = nullptr;
	Vector4* materialData_ = nullptr;
};


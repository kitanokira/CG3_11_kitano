#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "../../Math/Transform.h"


class Sprite
{
public:
	Sprite(ID3D12Device* device);
	~Sprite();

	// 更新処理
	void Update(const Transform& transform,const Transform& uvTransform, int index);

	// 描画処理
	void Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color, int index);

	void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) {
		textureHandle_ = textureHandle;
	}

private:
	//描画上限
	static constexpr int kMaxDrawCount = 128;

	void VertexResource(ID3D12Device* device);//VertexResource作成関数
	void TransformationMatrixResource(ID3D12Device* device);//トランスフォーム作成関数
	void MaterialResource(ID3D12Device* device); //マテリアル作成関数
	void IndexResource(ID3D12Device* device);//indexResource作成関数

	//セットされたハンドルを覚えておく変数
	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

	// 頂点バッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// インデックスバッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	// CBufferを配列にする
	// 
	// WVP行列バッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResources_[kMaxDrawCount];
	TransformationMatrix* transformationMatrixDatas_[kMaxDrawCount] = {};
	//マテリアル(色)バッファ関連
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResources_[kMaxDrawCount];
	Material* materialDatas_[kMaxDrawCount] = {};

};


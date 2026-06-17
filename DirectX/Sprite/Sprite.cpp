#include "Sprite.h"
#include <cassert>
#include"../../WIndow/WindowConfig.h"

// ─── バッファ作成用のヘルパー関数 ───
static ID3D12Resource* CreateBufferResource(ID3D12Device* device, size_t sizeInBytes) {
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;

	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = DXGI_FORMAT_UNKNOWN;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	ID3D12Resource* resource = nullptr;
	HRESULT hr = device->CreateCommittedResource(
		&uploadHeapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&resource)
	);
	assert(SUCCEEDED(hr));
	return resource;
}

// ─── コンストラクタ ───
Sprite::Sprite(ID3D12Device* device) {

	// 各種リソースの作成
	MaterialResource(device);
	VertexResource(device);
	IndexResource(device);
	TransformationMatrixResource(device);
}

// ─── デストラクタ ───
Sprite::~Sprite() {
	if (vertexResource_) {
		vertexResource_->Release();
	}
	if (indexResource_) { 
		indexResource_->Release();
	}
	for (int i = 0; i < kMaxDrawCount; i++) {
		if (transformationMatrixResources_[i]) {
			transformationMatrixResources_[i]->Unmap(0, nullptr);
			transformationMatrixResources_[i]->Release();
		}
		if (materialResources_[i]) {
			materialResources_[i]->Unmap(0, nullptr);
			materialResources_[i]->Release();
		}
	}
}

// ─── 頂点リソースの作成 ───
void Sprite::VertexResource(ID3D12Device* device) {
	vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * 4);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	//1枚目の三角形
	vertexData[0].position = { 0.0f,360.0f,0.0f,1.0f };//左下
	vertexData[0].texcoord = { 0.0f,1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };
	vertexData[1].position = { 0.0f,0.0f,0.0f,1.0f };//左上
	vertexData[1].texcoord = { 0.0f,0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };
	vertexData[2].position = { 640.0f,360.0f,0.0f,1.0f };//右下
	vertexData[2].texcoord = { 1.0f,1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };
	vertexData[3].position = { 640.0f,0.0f,0.0f,1.0f };//右上
	vertexData[3].texcoord = { 1.0f,0.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };
	

	vertexResource_->Unmap(0, nullptr); // マップ解除しておくとより安全です
}

// ─── 行列リソースの作成 ───
void Sprite::TransformationMatrixResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		transformationMatrixResources_[i] = CreateBufferResource(device, sizeof(TransformationMatrix));
		transformationMatrixResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixDatas_[i]));
		transformationMatrixDatas_[i]->WVP = MakeIdentity4x4();
	}
}

// ─── マテリアルリソースの作成 ───
void Sprite::MaterialResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		// Vector4（色データ）1個分のバッファを作る
		materialResources_[i] = CreateBufferResource(device, sizeof(Material));
		materialResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&materialDatas_[i]));
		materialDatas_[i]->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // 初期値は白

		materialDatas_[i]->enableLighting = false;
		materialDatas_[i]->padding[0] = 0.0f;
		materialDatas_[i]->padding[1] = 0.0f;
		materialDatas_[i]->padding[2] = 0.0f;
		//単位行列で初期化
		materialDatas_[i]->uvTransform = MakeIdentity4x4();
	}
}

// ─── インデックスバッファの作成 ───
void Sprite::IndexResource(ID3D12Device* device) {
	indexResource_ = CreateBufferResource(device, sizeof(uint32_t) * 6);

	//リソースの先頭のアドレスから使う
	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
	//使用するリソースのサイズはインデックス６つ分のサイズ
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
	//インデックスはuint32_tとする
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	//インデックスリソースにデータを書き込む
	uint32_t* indexDataSprite = nullptr;
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexDataSprite));

	indexDataSprite[0] = 0; indexDataSprite[1] = 1; indexDataSprite[2] = 2; // 1つ目の三角形
	indexDataSprite[3] = 1; indexDataSprite[4] = 3; indexDataSprite[5] = 2; // 2つ目の三角形

	indexResource_->Unmap(0, nullptr);
}

// ─── 更新処理 ───
void Sprite::Update(const Transform& transform,const Transform& uvTransform, int index) {
	// 行列の再計算と書き込み
	Matrix4x4 worldMatrixSprite = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 viewMatrixSprite = MakeIdentity4x4();
	Matrix4x4 projectionMatrixSprite = MakeOrthographicMatrix(0.0f, 0.0f, float(kClientWidth), float(kClientHeight), 0.0f, 100.0f);

	transformationMatrixDatas_[index]->WVP = Multiply(worldMatrixSprite, Multiply(viewMatrixSprite, projectionMatrixSprite));
	transformationMatrixDatas_[index]->World = worldMatrixSprite;

	// UV変換行列の更新
	materialDatas_[index]->uvTransform = MakeAffineMatrix(
		uvTransform.scale,
		uvTransform.rotate,
		uvTransform.translate
	);
}

// ─── 描画コマンドを積む ───
void Sprite::Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color, int index) {
	// 毎フレーム色を上書き（GPUに即反映）
	materialDatas_[index]->color = color;

	//マテリアル(色)をスプライト専用のデータで「上書き」する (RootParameterIndex 0番)
	commandList->SetGraphicsRootConstantBufferView(0, materialResources_[index]->GetGPUVirtualAddress());

	//頂点バッファをスプライト用に切り替え
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);

	//IBVを設定
	commandList->IASetIndexBuffer(&indexBufferView_);

	// 行列(WVP)をスプライト用に切り替え (RootParameterIndex 1番)
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResources_[index]->GetGPUVirtualAddress());

	//テクスチャ(SRV)をセットする (RootParameterIndex 2番)
	commandList->SetGraphicsRootDescriptorTable(2, textureHandle_);

	// 4. 描画　６個のインデックスを使用すし１つのインスタンスを描画
	commandList->DrawIndexedInstanced(6, 1, 0, 0,0);
}
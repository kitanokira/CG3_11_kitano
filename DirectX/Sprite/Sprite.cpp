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
	TransformationMatrixResource(device);
}

// ─── デストラクタ ───
Sprite::~Sprite() {
	if (vertexResource_) {
		vertexResource_->Release();
	}
	if (transformationMatrixResource_) {
		transformationMatrixResource_->Unmap(0, nullptr);
		transformationMatrixResource_->Release();
	}
	if (materialResource_) {
		materialResource_->Unmap(0, nullptr);
		materialResource_->Release();
	}
}

// ─── 頂点リソースの作成 ───
void Sprite::VertexResource(ID3D12Device* device) {
	vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * 6);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	//1枚目の三角形
	vertexData[0].position = { 0.0f,360.0f,0.0f,1.0f };//左下
	vertexData[0].texcoord = { 0.0f,1.0f };
	vertexData[1].position = { 0.0f,0.0f,0.0f,1.0f };//左上
	vertexData[1].texcoord = { 0.0f,0.0f };
	vertexData[2].position = { 640.0f,360.0f,0.0f,1.0f };//右下
	vertexData[2].texcoord = { 1.0f,1.0f };
	//2枚目の三角形
	vertexData[3].position = { 0.0f,0.0f,0.0f,1.0f };//左上
	vertexData[3].texcoord = { 0.0f,0.0f };
	vertexData[4].position = { 640.0f,0.0f,0.0f,1.0f };//右上
	vertexData[4].texcoord = { 1.0f,0.0f };
	vertexData[5].position = { 640.0f,360.0f,0.0f,1.0f };//右下
	vertexData[5].texcoord = { 1.0f,1.0f };

	vertexResource_->Unmap(0, nullptr); // マップ解除しておくとより安全です
}

// ─── 行列リソースの作成 ───
void Sprite::TransformationMatrixResource(ID3D12Device* device) {
	transformationMatrixResource_ = CreateBufferResource(device, sizeof(Matrix4x4));
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
	*transformationMatrixData_ = MakeIdentity4x4();
}

// ─── マテリアルリソースの作成 ───
void Sprite::MaterialResource(ID3D12Device* device) {
	// Vector4（色データ）1個分のバッファを作る
	materialResource_ = CreateBufferResource(device, sizeof(Vector4));
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	*materialData_ = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // 初期値は白
}

// ─── 更新処理 ───
void Sprite::Update(const Transform& transform) {
	// 行列の再計算と書き込み
	Matrix4x4 worldMatrixSprite = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 viewMatrixSprite = MakeIdentity4x4();
	Matrix4x4 projectionMatrixSprite = MakeOrthographicMatrix(0.0f, 0.0f, float(kClientWidth), float(kClientHeight), 0.0f, 100.0f);

	*transformationMatrixData_ = Multiply(worldMatrixSprite, Multiply(viewMatrixSprite, projectionMatrixSprite));

}

// ─── 描画コマンドを積む ───
void Sprite::Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color) {
	// 毎フレーム色を上書き（GPUに即反映）
	*materialData_ = color;

	//マテリアル(色)をスプライト専用のデータで「上書き」する (RootParameterIndex 0番)
	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());

	//頂点バッファをスプライト用に切り替え
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);

	// 行列(WVP)をスプライト用に切り替え (RootParameterIndex 1番)
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

	//テクスチャ(SRV)をセットする (RootParameterIndex 2番)
	commandList->SetGraphicsRootDescriptorTable(2, textureHandle_);

	// 4. 描画
	commandList->DrawInstanced(6, 1, 0, 0);
}
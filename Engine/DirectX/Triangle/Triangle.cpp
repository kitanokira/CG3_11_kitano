#include"Triangle.h"
#include <cassert>
#include"../../Utility/StringUtil.h"
#include"../../Window/WindowConfig.h"

Triangle::Triangle(ID3D12Device* device) {
	

	/*==================
	MaterialResourceの設定
	==================*/
	MaterialResource(device);

	/*==================
	WvpResourceの設定
	==================*/
	WvpResource(device);

	/*==================
	DirectionalLightResourceの設定
	==================*/
	DirectionalLightResource(device);

	/*==========
	VertexResource生成
	============*/
	VertexResource(device);
}

Triangle::~Triangle() {
	// ComPtrなので明示的なRelease不要。
}


void Triangle::Update(const Transform& transform, const  Transform& cameraTransform, const Transform& uvTransform, int index) {
	Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	Matrix4x4 viewMatrix = Inverse(cameraMatrix);
	Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);

	//GPU上のバッファ（にMapされたメモリ）を直接書き換える
	wvpDatas_[index]->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

	wvpDatas_[index]->World = worldMatrix;

	// UV変換行列の更新
	materialDatas_[index]->uvTransform = MakeAffineMatrix(
		uvTransform.scale,
		uvTransform.rotate,
		uvTransform.translate
	);
}

//VertexResourceの設定
void Triangle::VertexResource(
	ID3D12Device* device) {

#pragma region VertexResourceを生成する
	vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * 6);

#pragma endregion

#pragma region vertexBufferView_を作成する
	//頂点バッファビューを作成する

	//リソースの先頭のアドレスから使う
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	//使用するリソースのサイズは頂点3つ分のサイズ
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	//１頂点あたりのサイズ
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

#pragma endregion

#pragma region Resourceにデータを書き込む
	VertexData* vertexData = nullptr;
	//書き込むためのアドレスを取得
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	//左下
	vertexData[0].position = { -0.5f,-0.5f,0.0f,1.0f };
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };
	//上
	vertexData[1].position = { 0.0f,0.5f,0.0f,1.0f };
	vertexData[1].texcoord = { 0.5f, 0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };
	//右下
	vertexData[2].position = { 0.5f,-0.5f,0.0f,1.0f };
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };


	// 左下2
	vertexData[3].position = { -0.5f,-0.5f, 0.5f, 1.0f };
	vertexData[3].texcoord = { 0.0f, 1.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };
	// 上2
	vertexData[4].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[4].texcoord = { 0.5f, 0.0f };
	vertexData[4].normal = { 0.0f, 0.0f, -1.0f };
	// 右下2
	vertexData[5].position = { 0.5f,-0.5f,-0.5f, 1.0f };
	vertexData[5].texcoord = { 1.0f, 1.0f };
	vertexData[5].normal = { 0.0f, 0.0f, -1.0f };

#pragma endregion
}

//MaterialResourceの設定
void Triangle::MaterialResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		//マテリアル用のリソースを設定する。今回はcolor１つ分のサイズを用意する
		materialResources_[i] = CreateBufferResource(device, sizeof(Material));

		//マテリアルのデータを書き込む
		//書き込むためのアドレスを取得
		materialResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&materialDatas_[i]));
		//色を書き込む
		materialDatas_[i]->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // 初期値は白
		materialDatas_[i]->enableLighting = true;
		materialDatas_[i]->padding[0] = 0.0f;
		materialDatas_[i]->padding[1] = 0.0f;
		materialDatas_[i]->padding[2] = 0.0f;
		materialDatas_[i]->uvTransform = MakeIdentity4x4();
	}
}

//WvpResourceの設定
void Triangle::WvpResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		//Wvp用のリソースを設定する。Matrix4x4１つ分のサイズを用意する
		wvpResources_[i] = CreateBufferResource(device, sizeof(TransformationMatrix));
		//書き込むためのアドレスを取得
		wvpResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&wvpDatas_[i]));
		//単位行列を書き込む
		wvpDatas_[i]->WVP = MakeIdentity4x4();
	}
}

//DirectionalLightResourcの設定
void Triangle::DirectionalLightResource(ID3D12Device* device) {
	directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));

	//デフォルト値
	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData_->intensity = 1.0f;
}

//BufferResourceを生成する関数
Microsoft::WRL::ComPtr<ID3D12Resource> Triangle::CreateBufferResource(
	ID3D12Device* device, size_t sizeInBytes) {
	HRESULT hr;
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;//UploadHeapを使う
	//頂点リソースの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	//バッファリソース。テクスチャの場合はまた別の設定をする
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;// リソースのサイズ。今回はVector4を３頂点分
	//バッファの場合はこれからは１にする決まり
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.SampleDesc.Count = 1;
	//バッファの場合はこれにする決まり
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	//実際に頂点リソースを作る
	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	hr = device->CreateCommittedResource(&uploadHeapProperties, D3D12_HEAP_FLAG_NONE,
		&resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));

	return resource;
}

void Triangle::SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle) {
	textureSrvHandleGPU_ = srvHandle;
}


void Triangle::Draw(
	ID3D12GraphicsCommandList* commandList, const Vector4& color, int index) {

	// 毎フレーム色を上書き（GPUに即反映）
	materialDatas_[index]->color = color;

#pragma region コマンドを積む
	/*========================================================================
	  1. 3D三角形の描画処理
	========================================================================*/

	// 3D用のVBVを設定（3D三角形用のデータ）
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);//VBVを設定
	//wvp用のCbufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, wvpResources_[index]->GetGPUVirtualAddress());
	//マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResources_[index]->GetGPUVirtualAddress());

	//SRVのDescriptorTableの先頭を設定。2はrootOarameter[2]である。
	commandList->SetGraphicsRootDescriptorTable(2, textureSrvHandleGPU_);
	commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
	//描画!(DrawCall/ドローコール)。３頂点で１つのインスタンス。
	commandList->DrawInstanced(6, 1, 0, 0);

#pragma endregion
}


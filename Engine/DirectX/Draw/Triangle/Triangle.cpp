#include"Triangle.h"
#include"../../Renderer/Camera/Camera.h"
#include"../../../Utility/StringUtil.h"
#include"../../../Window/WindowConfig.h"
#include"../../Renderer/DirectXCommon.h"


Triangle::Triangle() {
	
	/*==========
	VertexResource生成
	============*/
	VertexResource();

	defaultMaterial_.Initialize();
}

Triangle::~Triangle() {
	// ComPtrなので明示的なRelease不要。
}

//VertexResourceの設定
void Triangle::VertexResource() {

#pragma region VertexResourceを生成する
	vertexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(VertexData) * 6);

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


void Triangle::Draw(const WorldTransform& worldTransform, const Camera& camera,
	const Material* material, const D3D12_GPU_DESCRIPTOR_HANDLE* textureHandle) {

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	const Material& useMaterial = material ? *material : defaultMaterial_;
	D3D12_GPU_DESCRIPTOR_HANDLE useTexture = textureHandle ? *textureHandle : defaultTextureSrvHandleGPU_;

	// material.TransferData(); ← 削除。Setter呼び出し時点で既にGPUへ反映済み

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(0, useMaterial.GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(1, worldTransform.GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(2, camera.GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(3, useTexture);
	commandList->SetGraphicsRootConstantBufferView(5, camera.GetGPUVirtualAddressForPS());
	commandList->DrawInstanced(6, 1, 0, 0);
}
#include "ParticleSystem.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Graphics/TextureManager.h"
#include "Camera/Camera.h"

void ParticleSystem::Initialize() {
	auto* dx = DirectXCommon::GetInstance();

	// ───  板ポリの頂点バッファ(1x1の四角形を、三角形2枚=6頂点で作る) ───
	vertexResource_ = dx->CreateBufferResource(sizeof(VertexData) * 6);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	// 中心が原点、一辺が1。Yが上方向(3D座標系)。カメラ側(-Z)を向いた板
	// 三角形1枚目: 左上 → 右上 → 左下
	vertexData[0] = { { -0.5f,  0.5f, 0.0f, 1.0f },{ 0.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[1] = { { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[2] = { { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	// 三角形2枚目: 左下 → 右上 → 右下
	vertexData[3] = { { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[4] = { { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[5] = { { 0.5f, -0.5f, 0.0f, 1.0f },{ 1.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };

	vertexResource_->Unmap(0, nullptr);

	// ───  粒の配列バッファ(最大kMaxInstance個ぶん。Mapしたままにして、毎フレーム書き換える) ───
	instancingResource_ = dx->CreateBufferResource(sizeof(ParticleForGPU) * kMaxInstance);
	instancingResource_->Map(0, nullptr, reinterpret_cast<void**>(&instancingData_));

	// 念のため、全部を「単位行列・白」で初期化しておく(書き込んでいない部分が、ゴミにならないように)
	for (uint32_t i = 0; i < kMaxInstance; ++i) {
		instancingData_[i].world = MakeIdentity4x4();
		instancingData_[i].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	// ─── StructuredBufferのSRVを作る(Textureとは、設定が違う) ───
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;                                      // 構造体の並びは自由なので「不明」
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;                        // TextureではなくBufferとして使う
	srvDesc.Buffer.FirstElement = 0;                                           // 先頭から
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	srvDesc.Buffer.NumElements = kMaxInstance;                                 // 要素の数
	srvDesc.Buffer.StructureByteStride = sizeof(ParticleForGPU);               // 1要素の大きさ

	dx->GetDevice()->CreateShaderResourceView(
		instancingResource_.Get(), &srvDesc, dx->GetSRVCPUDescriptorHandle(kSrvIndex));
	instancingSrvHandleGPU_ = dx->GetSRVGPUDescriptorHandle(kSrvIndex);
}

void ParticleSystem::Draw(const Camera& camera, int textureHandle) {
	// ─── 粒のデータを書き込む ───
	for (uint32_t i = 0; i < kNumInstance; ++i) {
		const float x = (static_cast<float>(i) - 4.5f) * 0.8f; // 横一列に並べる
		instancingData_[i].world = MakeAffineMatrix({ 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { x, 1.0f, 0.0f });
		instancingData_[i].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// Particle用のRootSignature / PSOに切り替える
	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Particle);

	// 使うテクスチャ(-1なら白1x1)
	const D3D12_GPU_DESCRIPTOR_HANDLE texture = (textureHandle >= 0)
		? TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle))
		: TextureManager::GetInstance()->GetWhiteTextureSRVHandle();

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootDescriptorTable(0, instancingSrvHandleGPU_);               // 粒の配列 (VS, t0)
	commandList->SetGraphicsRootConstantBufferView(1, camera.GetGPUVirtualAddress());      // カメラ (VS, b0)
	commandList->SetGraphicsRootDescriptorTable(2, texture);                               // テクスチャ (PS, t0)

	// 6頂点の板ポリを、kNumInstance個、1回で描く
	commandList->DrawInstanced(6, kNumInstance, 0, 0);
}
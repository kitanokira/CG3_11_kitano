#include"Sphere.h"
#include <cmath>
#include"../Renderer/Camera/Camera.h"
#include"../../WIndow/WindowConfig.h"
#include"..\D3D12ResourceUtils.h"

#include "Sphere.h"
#include <cmath>
#include "../Renderer/DirectXCommon.h"
#include "../Renderer/PipelineManager/PipelineManager.h"
#include "../Renderer/LightManager/LightManager.h"
#include "../Renderer/Camera/Camera.h"
#include "../../WIndow/WindowConfig.h"

using namespace DX12Util;

Sphere::Sphere() {
	VertexResource();
	IndexResource();

	// デフォルトマテリアルを初期化(白色・UV変換なしがデフォルト値のまま)
	defaultMaterial_.Initialize();
}

Sphere::~Sphere() {
	// すべてComPtrが自動で解放してくれるので何もしなくてOK
}

// ─── インデックスリソースの作成 ───
void Sphere::IndexResource() {
	indexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(uint32_t) * kIndexCount);

	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * kIndexCount;
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	uint32_t* indexData = nullptr;
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData));

	uint32_t idx = 0;
	for (uint32_t latIndex = 0; latIndex < kSubdivision; ++latIndex) {
		for (uint32_t lonIndex = 0; lonIndex < kSubdivision; ++lonIndex) {
			uint32_t base = latIndex * (kSubdivision + 1) + lonIndex;

			// 1つ目の三角形
			indexData[idx++] = base;
			indexData[idx++] = base + (kSubdivision + 1);
			indexData[idx++] = base + 1;

			// 2つ目の三角形
			indexData[idx++] = base + 1;
			indexData[idx++] = base + (kSubdivision + 1);
			indexData[idx++] = base + (kSubdivision + 1) + 1;
		}
	}

	indexResource_->Unmap(0, nullptr);
}

// ───Vertexリソースの作成 ───
void Sphere::VertexResource() {
	vertexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(VertexData) * kVertexCount);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * kVertexCount;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	const float pi = 3.14159265358979f;
	const float kLonEvery = pi * 2.0f / float(kSubdivision); // 経度1分の角度
	const float kLatEvery = pi / float(kSubdivision);         // 緯度1分の角度

	uint32_t idx = 0;
	//緯度の方向に分割
	for (uint32_t latIndex = 0; latIndex <= kSubdivision; ++latIndex) {
		float lat = -pi / 2.0f + kLatEvery * latIndex; // θ

		//経度の方向に分割しながら線を描く
		for (uint32_t lonIndex = 0; lonIndex <= kSubdivision; ++lonIndex) {
			float lon = lonIndex * kLonEvery + (pi / 2.0f); // 90度オフセットを加えて正面に合わせる // φ


			// texcoord
			float u = float(lonIndex) / float(kSubdivision);
			float v = 1.0f - float(latIndex) / float(kSubdivision);

			vertexData[idx].position = { cos(lat) * cos(lon), sin(lat), cos(lat) * sin(lon), 1.0f };
			vertexData[idx].texcoord = { u, v };
			vertexData[idx].normal = { cos(lat) * cos(lon), sin(lat), cos(lat) * sin(lon) };
			++idx;
		}
	}

	vertexResource_->Unmap(0, nullptr);
}


void Sphere::Draw(const WorldTransform& worldTransform, const Camera& camera,
	const Material* material, const D3D12_GPU_DESCRIPTOR_HANDLE* textureHandle) {

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	const Material& useMaterial = material ? *material : defaultMaterial_;

	D3D12_GPU_DESCRIPTOR_HANDLE useTexture = textureHandle ? *textureHandle : defaultTextureSrvHandleGPU_;

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->IASetIndexBuffer(&indexBufferView_);

	commandList->SetGraphicsRootConstantBufferView(0, useMaterial.GetGPUVirtualAddress());       // Material (PS, b0)
	commandList->SetGraphicsRootConstantBufferView(1, worldTransform.GetGPUVirtualAddress());    // WorldTransform (VS, b0)
	commandList->SetGraphicsRootConstantBufferView(2, camera.GetGPUVirtualAddress());             // Camera (VS, b1)
	commandList->SetGraphicsRootDescriptorTable(3, useTexture);                                   // Texture
	commandList->SetGraphicsRootConstantBufferView(5, camera.GetGPUVirtualAddressForPS());
	commandList->DrawIndexedInstanced(kIndexCount, 1, 0, 0, 0);
}
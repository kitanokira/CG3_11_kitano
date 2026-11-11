#include "Skysphere.h"
#include <cmath>
#include "Camera/Camera.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Graphics/TextureManager.h"
#include "Math/Vector.h"

namespace {
// 空の頂点(位置と、画像の横位置のためのUV。法線は使わない)
// Sky用パイプラインの入力(POSITION float3 + TEXCOORD float2)と、並びを必ず合わせる
struct SkyVertex {
	Vector3 position;
	Vector2 texcoord;
};
}

Skysphere::Skysphere() : Renderable(RenderPhase::Background) {
	CreateVertexBuffer();
	CreateIndexBuffer();
}

void Skysphere::CreateVertexBuffer() {
	vertexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(SkyVertex) * kVertexCount);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(SkyVertex) * kVertexCount;
	vertexBufferView_.StrideInBytes = sizeof(SkyVertex);

	SkyVertex* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	const float pi = 3.14159265358979f;
	const float lonEvery = pi * 2.0f / float(kSubdivision);   // 経度1分の角度
	const float latEvery = pi / float(kSubdivision);          // 緯度1分の角度

	uint32_t idx = 0;
	for (uint32_t latIndex = 0; latIndex <= kSubdivision; ++latIndex) {
		const float lat = -pi / 2.0f + latEvery * latIndex;   // 下(-90度)から上(+90度)へ
		for (uint32_t lonIndex = 0; lonIndex <= kSubdivision; ++lonIndex) {
			const float lon = lonIndex * lonEvery;
			vertexData[idx].position = { std::cos(lat) * std::cos(lon), std::sin(lat), std::cos(lat) * std::sin(lon) };
			vertexData[idx].texcoord = { float(lonIndex) / float(kSubdivision), 1.0f - float(latIndex) / float(kSubdivision) };
			++idx;
		}
	}
	vertexResource_->Unmap(0, nullptr);
}

void Skysphere::CreateIndexBuffer() {
	indexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(uint32_t) * kIndexCount);

	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * kIndexCount;
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	uint32_t* indexData = nullptr;
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData));

	uint32_t idx = 0;
	for (uint32_t latIndex = 0; latIndex < kSubdivision; ++latIndex) {
		for (uint32_t lonIndex = 0; lonIndex < kSubdivision; ++lonIndex) {
			const uint32_t base = latIndex * (kSubdivision + 1) + lonIndex;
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

void Skysphere::Draw(const Camera& camera) {
	if (!hasTexture_) {
		return;   // 画像が未設定のあいだは、描かない
	}

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// Sky用のルートシグネチャ・PSOを設定する(前回と同じ設定なら、Bindが省略してくれる)
	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Sky);

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->IASetIndexBuffer(&indexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(0, camera.GetGPUVirtualAddress());   // [0] Camera (VS, b0)
	commandList->SetGraphicsRootDescriptorTable(1,
		TextureManager::GetInstance()->GetSRVHandle(textureHandle_));                    // [1] 空の画像 (PS, t0)
	commandList->DrawIndexedInstanced(kIndexCount, 1, 0, 0, 0);
}

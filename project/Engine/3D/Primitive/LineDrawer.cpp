#include "LineDrawer.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Camera/CameraManager.h"
#include"Math/Color.h"
#include <cassert>

std::unique_ptr<LineDrawer> LineDrawer::sInstance_ = nullptr;

LineDrawer* LineDrawer::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<LineDrawer>(ConstructorKey());
	}
	return sInstance_.get();
}

void LineDrawer::Terminate() {
	sInstance_.reset(); // ここで確実にComPtr達が解放される
}

void LineDrawer::Initialize() {
	CreateVertexBuffer();
}

void LineDrawer::CreateVertexBuffer() {
	vertexBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(
		sizeof(VertexPosColor) * kMaxVertexCount);

	vbView_.BufferLocation = vertexBuffer_->GetGPUVirtualAddress();
	vbView_.SizeInBytes = sizeof(VertexPosColor) * kMaxVertexCount;
	vbView_.StrideInBytes = sizeof(VertexPosColor);

	vertexBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&vertexMap_));
}

void LineDrawer::Reset() {
	vertexCount_ = 0;
}

void LineDrawer::AddLine(const Vector3& p1, const Vector3& p2, const Vector4& color) {
	if (vertexCount_ + 2 > kMaxVertexCount) {
		return;
	}
	vertexMap_[vertexCount_++] = { p1, color };
	vertexMap_[vertexCount_++] = { p2, color };
}

void LineDrawer::AddLine(const Vector3& p1, const Vector3& p2, uint32_t colorCode) {
	AddLine(p1, p2, ColorCodeToVector4(colorCode));
}

void LineDrawer::Draw() {
	if (vertexCount_ == 0) {
		return;
	}
	// 今のアクティブカメラで描く(カメラの切り替えは、CameraManagerで行う)
	const Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
	assert(camera != nullptr && "CameraManagerにカメラを登録してください");
	if (camera == nullptr) {
		return;
	}

	auto commandList = DirectXCommon::GetInstance()->GetCommandList();

	PipelineManager::GetInstance()->Bind(commandList.Get(), PipelineKind::Primitive);

	D3D12_VERTEX_BUFFER_VIEW vbv = vbView_;
	vbv.SizeInBytes = sizeof(VertexPosColor) * vertexCount_;
	commandList->IASetVertexBuffers(0, 1, &vbv);

	commandList->SetGraphicsRootConstantBufferView(0, camera->GetGPUVirtualAddress());

	commandList->DrawInstanced(vertexCount_, 1, 0, 0);
}
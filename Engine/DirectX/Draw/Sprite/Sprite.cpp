#include "Sprite.h"
#include"../../Renderer/DirectXCommon.h"
#include "../../Renderer/PipelineManager/PipelineManager.h"
#include "../../TextureManager/TextureManager.h"
#include "../../../Window/WinApp.h"
#include "SpriteBatcher.h"  
#ifdef USE_IMGUI
#include <../externals/imgui/imgui.h>
#endif

// ─── static実体定義 ───
Microsoft::WRL::ComPtr<ID3D12Resource> Sprite::sVertexResource_;
D3D12_VERTEX_BUFFER_VIEW Sprite::sVertexBufferView_{};
Microsoft::WRL::ComPtr<ID3D12Resource> Sprite::sIndexResource_;
D3D12_INDEX_BUFFER_VIEW Sprite::sIndexBufferView_{};

// ─── 静的初期化 ───
void Sprite::StaticInitialize() {

	CreateSharedVertexResource();
	CreateSharedIndexResource();
}

void Sprite::StaticTerminate() {
	sVertexResource_.Reset();
	sIndexResource_.Reset();
}

// ─── 共有頂点バッファ(単位クアッド 0〜1) ───
void Sprite::CreateSharedVertexResource() {
	sVertexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(VertexData) * 4);

	sVertexBufferView_.BufferLocation = sVertexResource_->GetGPUVirtualAddress();
	sVertexBufferView_.SizeInBytes = sizeof(VertexData) * 4;
	sVertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	sVertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	// 単位クアッド(0,0)〜(1,1)。Yが下方向に増える2D画面座標系に合わせる
	vertexData[0].position = { 0.0f, 1.0f, 0.0f, 1.0f }; // 左下
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[1].position = { 0.0f, 0.0f, 0.0f, 1.0f }; // 左上
	vertexData[1].texcoord = { 0.0f, 0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[2].position = { 1.0f, 1.0f, 0.0f, 1.0f }; // 右下
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };

	vertexData[3].position = { 1.0f, 0.0f, 0.0f, 1.0f }; // 右上
	vertexData[3].texcoord = { 1.0f, 0.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };

	sVertexResource_->Unmap(0, nullptr);
}

// ─── 共有インデックスバッファ ───
void Sprite::CreateSharedIndexResource() {
	sIndexResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(uint32_t) * 6);

	sIndexBufferView_.BufferLocation = sIndexResource_->GetGPUVirtualAddress();
	sIndexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
	sIndexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	uint32_t* indexData = nullptr;
	sIndexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData));

	indexData[0] = 0; indexData[1] = 1; indexData[2] = 2;
	indexData[3] = 1; indexData[4] = 3; indexData[5] = 2;

	sIndexResource_->Unmap(0, nullptr);
}

// ─── ファクトリ ───
Sprite* Sprite::Create(uint32_t textureHandle, Vector2 position, Vector4 color,
	Vector2 anchorPoint, bool isFlipX, bool isFlipY) {
	Sprite* sprite = new Sprite();
	sprite->Initialize(textureHandle, position, color, anchorPoint, isFlipX, isFlipY);
	return sprite;
}

Sprite::~Sprite() {
	// ComPtrなので明示的なRelease不要
}

void Sprite::Initialize(uint32_t textureHandle, Vector2 position, Vector4 color,
	Vector2 anchorPoint, bool isFlipX, bool isFlipY) {

	textureHandle_ = textureHandle;
	position_ = position;
	color_ = color;
	anchorPoint_ = anchorPoint;
	isFlipX_ = isFlipX;
	isFlipY_ = isFlipY;

	CreateTransformConstBuffer();

	material_.Initialize();
	material_.SetLightingMode(LightingMode::None); // Spriteは常にライティングなし
	material_.SetColor(color_);

	dirty_ = true;
}

void Sprite::CreateTransformConstBuffer() {
	transformConstBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ConstBufferDataSpriteTransform));
	transformConstBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&transformConstMap_));
	transformConstMap_->WVP = MakeIdentity4x4();
	transformConstMap_->World = MakeIdentity4x4();
}

// ─── dirtyな時だけ行列を再計算 ───
void Sprite::UpdateMatrixIfDirty() {
	if (!dirty_) {
		return;
	}

	// ワールド行列: 単位クアッド(0~1) → サイズ拡大 → アンカーを原点に → 回転 → 座標移動
	Matrix4x4 scaleMatrix = MakeScaleMatrix({ size_.x, size_.y, 1.0f });
	Matrix4x4 anchorMatrix = MakeTranslateMatrix({ -anchorPoint_.x * size_.x, -anchorPoint_.y * size_.y, 0.0f });
	Matrix4x4 rotateMatrix = MakeRotateZMatrix(rotation_);
	Matrix4x4 translateMatrix = MakeTranslateMatrix({ position_.x, position_.y, 0.0f });

	Matrix4x4 worldMatrix = Multiply(scaleMatrix, Multiply(anchorMatrix, Multiply(rotateMatrix, translateMatrix)));

	Matrix4x4 viewMatrix = MakeIdentity4x4();
	Matrix4x4 projectionMatrix = MakeOrthographicMatrix(0.0f, 0.0f, float(WinApp::GetInstance()->GetClientWidth()), float(WinApp::GetInstance()->GetClientHeight()), 0.0f, 100.0f);

	transformConstMap_->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
	transformConstMap_->World = worldMatrix;

	// flipはUV変換で実現(ジオメトリの巻き順を崩さないため)
	Matrix4x4 flipScale = MakeScaleMatrix({ isFlipX_ ? -1.0f : 1.0f, isFlipY_ ? -1.0f : 1.0f, 1.0f });
	Matrix4x4 flipOffset = MakeTranslateMatrix({ isFlipX_ ? 1.0f : 0.0f, isFlipY_ ? 1.0f : 0.0f, 0.0f });
	// ユーザー指定分(スクロール・UV回転・UV拡縮)
	Matrix4x4 userUVMatrix = MakeAffineMatrix(uvTransform_.scale, uvTransform_.rotate, uvTransform_.translate);

	// flip → ユーザー指定 の順で合成
	Matrix4x4 uvMatrix = Multiply(flipScale, Multiply(flipOffset, userUVMatrix));
	material_.SetUVTransform(uvMatrix);

	dirty_ = false;
}

// ─── 描画の登録(その場では描かない) ───
void Sprite::Draw() {
	// 「このスプライトを描いてほしい」と、SpriteBatcherに注文を出す
	SpriteBatcher::GetInstance()->Submit(this);
}

// ─── その場で描く(SpriteBatcher::Flushから呼ばれる) ───
void Sprite::DrawImmediate() {
	UpdateMatrixIfDirty();

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Sprite);

	commandList->SetGraphicsRootConstantBufferView(0, material_.GetGPUVirtualAddress()); // Material (PS, b0)

	commandList->IASetVertexBuffers(0, 1, &sVertexBufferView_);
	commandList->IASetIndexBuffer(&sIndexBufferView_);

	commandList->SetGraphicsRootConstantBufferView(1, transformConstBuffer_->GetGPUVirtualAddress()); // Transform (VS, b0)

	D3D12_GPU_DESCRIPTOR_HANDLE srvHandle = TextureManager::GetInstance()->GetSRVHandle(textureHandle_);
	commandList->SetGraphicsRootDescriptorTable(2, srvHandle); // Texture

	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void Sprite::DrawImGui(const char* label) {
#ifdef USE_IMGUI
	ImGui::PushID(this);

	if (ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {

		// Position / Rotation / Size / AnchorPoint
		Vector2 position = position_;
		if (ImGui::DragFloat2("Position", &position.x, 1.0f)) {
			SetPosition(position);
		}

		float rotation = rotation_;
		if (ImGui::SliderAngle("Rotation", &rotation)) {
			SetRotation(rotation);
		}

		Vector2 size = size_;
		if (ImGui::DragFloat2("Size", &size.x, 1.0f)) {
			SetSize(size);
		}

		Vector2 anchor = anchorPoint_;
		if (ImGui::DragFloat2("AnchorPoint", &anchor.x, 0.01f, 0.0f, 1.0f)) {
			SetAnchorPoint(anchor);
		}

		// Color
		Vector4 color = color_;
		if (ImGui::ColorEdit4("Color", &color.x)) {
			SetColor(color);
		}

		// FlipX / FlipY
		bool flipX = isFlipX_;
		if (ImGui::Checkbox("FlipX", &flipX)) {
			SetIsFlipX(flipX);
		}
		ImGui::SameLine();
		bool flipY = isFlipY_;
		if (ImGui::Checkbox("FlipY", &flipY)) {
			SetIsFlipY(flipY);
		}

		// UVTransform
		Transform uv = uvTransform_;
		bool uvChanged = false;
		if (ImGui::DragFloat2("UVTranslate", &uv.translate.x, 0.01f)) uvChanged = true;
		if (ImGui::DragFloat("UVRotate", &uv.rotate.z, 0.01f)) uvChanged = true;
		if (ImGui::DragFloat2("UVScale", &uv.scale.x, 0.01f)) uvChanged = true;
		if (uvChanged) {
			SetUVTransform(uv);
		}
	}

	ImGui::PopID();
#else
	(void)label;   // 未使用警告を消す
#endif
}
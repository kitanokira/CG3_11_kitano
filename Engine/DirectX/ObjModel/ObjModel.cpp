#include "ObjModel.h"
#include <cstring>
#include "../Renderer/DirectXCommon.h"
#include "../Renderer/PipelineManager/PipelineManager.h"
#include "../Renderer/LightManager/LightManager.h"
#include "../TextureManager/TextureManager.h"
#include "../Renderer/Camera/Camera.h"
#include "../../Window/WindowConfig.h"

// ─── ファクトリ ───
ObjModel* ObjModel::CreateFromOBJ(const std::string& directoryPath, const std::string& filename) {
	ObjModel* model = new ObjModel();
	model->Initialize(directoryPath, filename);
	return model;
}

// ─── デストラクタ ───
ObjModel::~ObjModel() {
	// すべてComPtrが自動で解放してくれるので何もしなくてOK
}

// ─── 初期化 ───
void ObjModel::Initialize(const std::string& directoryPath, const std::string& filename) {
	modelData_ = LoadObjFile(directoryPath, filename);

	for (const auto& meshData : modelData_.meshes) {
		Mesh mesh;
		// 頂点数
		mesh.vertexCount =
			static_cast<uint32_t>(meshData.vertices.size());
		// テクスチャ名
		mesh.textureName = meshData.material.textureFilePath;
		// テクスチャ
		if (mesh.textureName.empty()) {
			// mtlにテクスチャが無い場合
			mesh.textureHandle =
				TextureManager::GetInstance()->GetWhiteTextureSRVHandle();
		}
		else {
			uint32_t handle =
				TextureManager::GetInstance()->Load(mesh.textureName);

			mesh.textureHandle =
				TextureManager::GetInstance()->GetSRVHandle(handle);
		}

		// VertexBuffer生成
		CreateVertexResource(mesh, meshData);

		// Meshを保存
		meshes_.push_back(std::move(mesh));
	}

	// デフォルトマテリアルを初期化(白色・UV変換なし)
	defaultMaterial_.Initialize();
}

// ─── 頂点リソースの作成 ───
void ObjModel::CreateVertexResource(Mesh& mesh, const MeshData& meshData) {
	mesh.vertexResource =
		DirectXCommon::GetInstance()->CreateBufferResource(
			sizeof(VertexData) * mesh.vertexCount);

	mesh.vertexBufferView.BufferLocation =
		mesh.vertexResource->GetGPUVirtualAddress();
	mesh.vertexBufferView.SizeInBytes =
		sizeof(VertexData) * mesh.vertexCount;
	mesh.vertexBufferView.StrideInBytes =
		sizeof(VertexData);

	// OBJから読んだ頂点データをそのままコピー
	VertexData* vertexData = nullptr;

	mesh.vertexResource->Map(
		0,
		nullptr,
		reinterpret_cast<void**>(&vertexData));
	std::memcpy(
		vertexData,
		meshData.vertices.data(),
		sizeof(VertexData) * mesh.vertexCount);
	mesh.vertexResource->Unmap(0, nullptr);
}

// ─── 描画(テクスチャ省略、自身のデフォルトテクスチャを使う) ───
void ObjModel::Draw(const WorldTransform& worldTransform, const Camera& camera, const Material* material) {
	DrawInternal(worldTransform, camera, -1, material);
}

// ─── 描画(テクスチャ差し替え) ───
void ObjModel::Draw(const WorldTransform& worldTransform, const Camera& camera,
	int textureHandle, const Material* material) {
	DrawInternal(worldTransform, camera, textureHandle, material);
}

// ─── 実際の描画処理 ───
void ObjModel::DrawInternal(const WorldTransform& worldTransform, const Camera& camera,
	int textureHandle, const Material* material) {

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Object3D);
	LightManager::GetInstance()->Bind(commandList);

	const Material& useMaterial = material ? *material : defaultMaterial_;

	for (const auto& mesh : meshes_) {

		D3D12_GPU_DESCRIPTOR_HANDLE useTexture = mesh.textureHandle;
		if (textureHandle >= 0) {
			useTexture = TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
		}

		commandList->IASetVertexBuffers(0, 1, &mesh.vertexBufferView);

		commandList->SetGraphicsRootConstantBufferView(0, useMaterial.GetGPUVirtualAddress());       // Material (PS, b0)
		commandList->SetGraphicsRootConstantBufferView(1, worldTransform.GetGPUVirtualAddress());    // WorldTransform (VS, b0)
		commandList->SetGraphicsRootConstantBufferView(2, camera.GetGPUVirtualAddress());             // Camera (VS, b1)
		commandList->SetGraphicsRootDescriptorTable(3, useTexture);                                // Texture

		commandList->DrawInstanced(mesh.vertexCount, 1, 0, 0);
	}
}
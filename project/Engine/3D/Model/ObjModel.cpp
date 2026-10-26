#include "ObjModel.h"
#include <cstring>
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Light/LightManager.h"
#include"Graphics/TextureManager.h"
#include "Camera/Camera.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

// ─── ファクトリ ───
std::unique_ptr<ObjModel> ObjModel::CreateFromOBJ(const std::string& directoryPath, const std::string& filename) {
	// 鍵(ConstructorKey)を渡して、make_uniqueで作る(newは使わない)
	auto model = std::make_unique<ObjModel>(ConstructorKey());
	model->Initialize(directoryPath, filename);
	return model;
}

// ─── デストラクタ ───
ObjModel::~ObjModel() {
	// すべてComPtrが自動で解放してくれるので何もしなくてOK
}

// ─── 初期化 ───
void ObjModel::Initialize(const std::string& directoryPath, const std::string& filename) {
	// 頂点データのCPU側コピーは、GPUへ転送し終えたら不要(この関数を抜けると自動で解放される)
	const ModelData modelData = LoadObjFile(directoryPath, filename);

	for (const auto& meshData : modelData.meshes) {
		meshes_.emplace_back();

		Mesh& mesh = meshes_.back();

		// 頂点数
		mesh.vertexCount =
			static_cast<uint32_t>(meshData.vertices.size());
		// テクスチャ名
		mesh.textureName = meshData.material.textureFilePath;
		// テクスチャ
		if (mesh.textureName.empty()) {
			// mtlにテクスチャが無い場合
			mesh.defaultTextureHandle =
				TextureManager::GetInstance()->GetWhiteTextureSRVHandle();
			mesh.textureHandle =
				TextureManager::GetInstance()->GetWhiteTextureSRVHandle();
		}
		else {
			uint32_t handle =
				TextureManager::GetInstance()->Load(mesh.textureName);

			mesh.defaultTextureHandle =
				TextureManager::GetInstance()->GetSRVHandle(handle);

			mesh.textureHandle =
				mesh.defaultTextureHandle;
		}

		// VertexBuffer生成
		CreateVertexResource(mesh, meshData);

		// Material(MTLに書かれていた見た目を、初期値にする)
		mesh.material.Initialize();
		mesh.material.SetColor(meshData.material.diffuseColor);
		mesh.material.SetSpecularColor(meshData.material.specularColor);
		mesh.material.SetShininess(meshData.material.shininess);
	}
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

// ───任意のメッシュをテクスチャ変更 ───
void ObjModel::SetMeshTexture(
	uint32_t meshIndex,
	uint32_t textureHandle) {
	if (meshIndex >= meshes_.size()) {
		return;
	}

	meshes_[meshIndex].textureHandle =
		TextureManager::GetInstance()->GetSRVHandle(textureHandle);
}

// ───任意のメッシュを元のテクスチャに戻す ───
void ObjModel::ResetMeshTexture(
	uint32_t meshIndex) {
	if (meshIndex >= meshes_.size()) {
		return;
	}

	meshes_[meshIndex].textureHandle =
		meshes_[meshIndex].defaultTextureHandle;
}

Mesh& ObjModel::GetMesh(uint32_t meshIndex) {
	assert(meshIndex < meshes_.size());
	return meshes_[meshIndex];
}

const Mesh& ObjModel::GetMesh(uint32_t meshIndex) const {
	assert(meshIndex < meshes_.size());
	return meshes_[meshIndex];
}

uint32_t ObjModel::GetMeshCount() const {
	return static_cast<uint32_t>(meshes_.size());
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

// ─── 1メッシュをインスタンシングで描く(ModelBatcher用) ───
void ObjModel::DrawMeshInstanced(uint32_t meshIndex,
	D3D12_GPU_VIRTUAL_ADDRESS transformAddress,
	D3D12_GPU_VIRTUAL_ADDRESS materialAddress,
	const Camera& camera, int textureHandle, uint32_t instanceCount) {

	assert(meshIndex < meshes_.size());
	assert(instanceCount > 0);

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Object3D);
	LightManager::GetInstance()->Bind(commandList);

	const Mesh& mesh = meshes_[meshIndex];

	//textureの指定
	D3D12_GPU_DESCRIPTOR_HANDLE useTexture = mesh.textureHandle;
	if (textureHandle >= 0) {
		useTexture = TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
	}

	commandList->IASetVertexBuffers(0, 1, &mesh.vertexBufferView);

	// DrawInternalと同じ渡し方。MaterialとTransformは、N個ぶんの配列のアドレスを渡す
	commandList->SetGraphicsRootConstantBufferView(0, materialAddress);                          // Material配列 (PS, b0)
	commandList->SetGraphicsRootConstantBufferView(1, transformAddress);                         // 行列配列 (VS, b0)
	commandList->SetGraphicsRootConstantBufferView(2, camera.GetGPUVirtualAddress());            // Camera (VS, b1)
	commandList->SetGraphicsRootDescriptorTable(3, useTexture);                                  // Texture
	commandList->SetGraphicsRootConstantBufferView(5, camera.GetGPUVirtualAddressForPS());
	commandList->DrawInstanced(mesh.vertexCount, instanceCount, 0, 0);
}

// ─── 実際の描画処理 ───
void ObjModel::DrawInternal(const WorldTransform& worldTransform, const Camera& camera,
	int textureHandle, const Material* material) {

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Object3D);
	LightManager::GetInstance()->Bind(commandList);


	for (const auto& mesh : meshes_) {

		const Material* useMaterial = nullptr;

		if (material) {
			// DrawでMaterialが渡されたら全Mesh共通で使う
			useMaterial = material;
		}
		else {
			// Mesh自身のMaterialを使う
			useMaterial = &mesh.material;
		}

		D3D12_GPU_DESCRIPTOR_HANDLE useTexture = mesh.textureHandle;
		if (textureHandle >= 0) {
			useTexture = TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
		}

		commandList->IASetVertexBuffers(0, 1, &mesh.vertexBufferView);

		commandList->SetGraphicsRootConstantBufferView(0, useMaterial->GetGPUVirtualAddress());       // Material (PS, b0)
		commandList->SetGraphicsRootConstantBufferView(1, worldTransform.GetGPUVirtualAddress());    // WorldTransform (VS, b0)
		commandList->SetGraphicsRootConstantBufferView(2, camera.GetGPUVirtualAddress());             // Camera (VS, b1)
		commandList->SetGraphicsRootDescriptorTable(3, useTexture);                                // Texture
		commandList->SetGraphicsRootConstantBufferView(5, camera.GetGPUVirtualAddressForPS());
		commandList->DrawInstanced(mesh.vertexCount, 1, 0, 0);
	}
}


// ─── ImGuiでMaterial編集 ───
void ObjModel::DrawImGui([[maybe_unused]] WorldTransform& worldTransform, [[maybe_unused]] const char* label) {
#ifdef USE_IMGUI

	ImGui::PushID(this);

	if (ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {


		ImGui::DragFloat3("Translate", &worldTransform.translation_.x, 0.01f);
		ImGui::DragFloat3("Rotate", &worldTransform.rotation_.x, 0.01f);
		ImGui::DragFloat3("Scale", &worldTransform.scale_.x, 0.01f);


		// ── Material(Meshごと) ──
		for (uint32_t i = 0; i < meshes_.size(); ++i) {
			Mesh& mesh = meshes_[i];

			ImGui::PushID(static_cast<int>(i));

			std::string headerLabel = "Material " + std::to_string(i + 1);
			mesh.material.DrawImGui(headerLabel.c_str());

			ImGui::PopID();
		}
	}

	ImGui::PopID();
#endif
}

void ObjModel::DrawTextureSwitchImGui([[maybe_unused]] const std::vector<std::pair<std::string, uint32_t>>& textureOptions) {
#ifdef USE_IMGUI

	ImGui::PushID(this);

	if (ImGui::CollapsingHeader("Texture", ImGuiTreeNodeFlags_DefaultOpen)) {

		// 選択状態の初期化はループの外で1回だけ、かつインスタンスごとに独立させる
		if (textureSelectedIndex_.size() != meshes_.size()) {
			textureSelectedIndex_.assign(meshes_.size(), -1);
		}

		// Comboの表示名リストもMesh共通なのでループの外で1回だけ作る
		std::vector<const char*> names;
		names.reserve(textureOptions.size());
		for (auto& option : textureOptions) {
			names.push_back(option.first.c_str());
		}

		for (uint32_t i = 0; i < meshes_.size(); ++i) {
			ImGui::PushID(static_cast<int>(i));

			std::string label = "Mesh " + std::to_string(i + 1);
			ImGui::Text("%s", label.c_str());

			if (ImGui::Combo("##TextureCombo", &textureSelectedIndex_[i], names.data(), static_cast<int>(names.size()))) {
				uint32_t handle = textureOptions[textureSelectedIndex_[i]].second;
				SetMeshTexture(i, handle);
			}

			ImGui::SameLine();
			if (ImGui::Button("Reset")) {
				ResetMeshTexture(i);
				textureSelectedIndex_[i] = -1;
			}

			ImGui::PopID();
		}
	}


	ImGui::PopID();
#endif
}
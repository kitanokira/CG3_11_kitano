#include "Water.h"
#include "3D/Model/ObjModel.h"
#include "Base/TimeManager.h"
#include "Camera/Camera.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Graphics/TextureManager.h"
#include "Light/LightManager.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

Water::Water() : Renderable(RenderPhase::Opaque) {
	layer = Layer::Water;   // 反射カメラが、水を描かないための印
	transform.Initialize();

	constBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(WaterData));
	constBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&constMap_));
	Update();   // 最初の1フレームから、正しい値が入っているようにする
}

void Water::Update() {
	transform.TransferMatrix();

	time_ += TimeManager::GetDeltaTime();

	constMap_->color = params.color;
	constMap_->reflectivity = params.reflectivity;
	// 法線マップがないときは、強さ0(白い1x1を読んでも、揺れないようにする)
	constMap_->normalStrength = (normalMapHandle_ >= 0) ? params.normalStrength : 0.0f;
	constMap_->tiling = params.tiling;
	constMap_->time = time_;
	constMap_->flowSpeed = params.flowSpeed;
}

void Water::Draw(const Camera& camera) {
	if (model_ == nullptr) {
		return;   // モデルがないあいだは、何も描かない
	}

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// Water用のルートシグネチャ・PSOを設定する(前回と同じ設定なら、Bindが省略してくれる)
	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Water);

	// 空の画像(環境マップ)は、LightManagerが持っているものを借りる。未設定なら白い1x1
	TextureManager* textureManager = TextureManager::GetInstance();
	const int environmentHandle = LightManager::GetInstance()->GetEnvironmentMap();
	const D3D12_GPU_DESCRIPTOR_HANDLE environmentSRV =
		environmentHandle >= 0
		? textureManager->GetSRVHandle(static_cast<uint32_t>(environmentHandle))
		: textureManager->GetWhiteTextureSRVHandle();

	// 法線マップ。未設定なら白い1x1(Updateで強さを0にしているので、揺れない)
	const D3D12_GPU_DESCRIPTOR_HANDLE normalSRV =
		normalMapHandle_ >= 0
		? textureManager->GetSRVHandle(static_cast<uint32_t>(normalMapHandle_))
		: textureManager->GetWhiteTextureSRVHandle();

	// 番号は、Pipeline/Definitions/WaterPipeline.cppのルートパラメーターの並びと同じ
	commandList->SetGraphicsRootConstantBufferView(0, transform.GetGPUVirtualAddress());        // [0] WorldTransform (VS, b0)
	commandList->SetGraphicsRootConstantBufferView(1, camera.GetGPUVirtualAddress());           // [1] Camera         (VS, b1)
	commandList->SetGraphicsRootConstantBufferView(2, constBuffer_->GetGPUVirtualAddress());    // [2] WaterData      (PS, b0)
	commandList->SetGraphicsRootConstantBufferView(3, camera.GetGPUVirtualAddressForPS());      // [3] CameraForPS    (PS, b1)
	commandList->SetGraphicsRootDescriptorTable(4, environmentSRV);                             // [4] 空の画像       (PS, t0)
	commandList->SetGraphicsRootDescriptorTable(5, normalSRV);                                  // [5] 法線マップ     (PS, t1)

	// モデルのメッシュを、1つずつ描く(どんな形のモデルでも、メッシュの数だけ繰り返す)
	for (uint32_t i = 0; i < model_->GetMeshCount(); ++i) {
		const Mesh& mesh = model_->GetMesh(i);
		commandList->IASetVertexBuffers(0, 1, &mesh.vertexBufferView);
		commandList->DrawInstanced(mesh.vertexCount, 1, 0, 0);
	}
}

void Water::DrawImGui([[maybe_unused]] const char* label) {
#ifdef USE_IMGUI
	ImGui::PushID(this);
	if (ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::DragFloat3("Translate", &transform.translation_.x, 0.01f);
		ImGui::DragFloat3("Scale", &transform.scale_.x, 0.01f);
		ImGui::DragFloat3("Rotate", &transform.rotation_.x, 0.01f);
		ImGui::ColorEdit4("Color", &params.color.x);
		ImGui::SliderFloat("Reflectivity (F0)", &params.reflectivity, 0.0f, 1.0f);
		ImGui::SliderFloat("Normal Strength", &params.normalStrength, 0.0f, 1.0f);
		ImGui::DragFloat("Tiling", &params.tiling, 0.001f, 0.001f, 2.0f);
		ImGui::DragFloat("Flow Speed", &params.flowSpeed, 0.001f, 0.0f, 0.5f);
	}
	ImGui::PopID();
#endif
}

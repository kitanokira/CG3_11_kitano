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

void Water::EnableReflection(uint32_t width, uint32_t height) {
	if (constBufferReflect_ != nullptr) {
		return;   // 2回呼ばれても、作り直さない
	}
	// 反射あり用の用紙を作る(反射を使わない水は、この分のメモリを使わない)
	constBufferReflect_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(WaterData));
	constBufferReflect_->Map(0, nullptr, reinterpret_cast<void**>(&constMapReflect_));
	*constMapReflect_ = {};

	reflection_.Initialize(width, height);   // 反射カメラと画像を作り、RenderSystem の名簿に載せる
	Update();                                // すぐに、用紙と反射の平面へ、値が入るようにする
}

void Water::Update() {
	transform.TransferMatrix();

	time_ += TimeManager::GetDeltaTime();

	// 用紙の値を書く。反射なし用と反射あり用で、違うのは useReflection だけ
	// (reflectionViewProjection は、反射カメラが動いたあとに決まるので、Draw で書く)
	auto writeParams = [this](WaterData* data, uint32_t useReflection) {
		data->color = params.color;
		data->reflectivity = params.reflectivity;
		// 法線マップがないときは、強さ0(白い1x1を読んでも、揺れないようにする)
		data->normalStrength = (normalMapHandle_ >= 0) ? params.normalStrength : 0.0f;
		data->tiling = params.tiling;
		data->time = time_;
		data->flowSpeed = params.flowSpeed;
		data->useReflection = useReflection;
		data->reflectionDistortion = params.reflectionDistortion;
		data->padding = 0.0f;
	};
	writeParams(constMap_, 0);
	if (constMapReflect_ != nullptr) {
		writeParams(constMapReflect_, 1);

		// 反射する平面 = 水の高さの、水平な面(親がいても正しい、ワールド座標のy)
		reflection_.SetPlane({ 0.0f, transform.GetData().world.m[3][1], 0.0f }, { 0.0f, 1.0f, 0.0f });
		reflection_.isEnabled = isVisible;   // 水を隠しているあいだは、反射の絵も描かない
	}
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

	// まず、「反射なし」(今までと同じ)を選んでおく。反射の画像の場所には、使わないが、ダミーの白い1x1を渡す
	D3D12_GPU_VIRTUAL_ADDRESS waterData = constBuffer_->GetGPUVirtualAddress();   // useReflection = 0 の用紙
	D3D12_GPU_DESCRIPTOR_HANDLE reflectionSRV = textureManager->GetWhiteTextureSRVHandle();

	// このカメラ用の反射の画像を、今フレーム作れていれば、反射あり(用紙と画像)に切り替える
	if (reflection_.IsReadyFor(camera)) {
		constMapReflect_->reflectionViewProjection = reflection_.GetViewProjectionMatrix();
		waterData = constBufferReflect_->GetGPUVirtualAddress();                  // useReflection = 1 の用紙
		reflectionSRV = textureManager->GetSRVHandle(reflection_.GetTextureHandle());
	}

	// 番号は、Pipeline/Definitions/WaterPipeline.cppのルートパラメーターの並びと同じ
	commandList->SetGraphicsRootConstantBufferView(0, transform.GetGPUVirtualAddress());        // [0] WorldTransform (VS, b0)
	commandList->SetGraphicsRootConstantBufferView(1, camera.GetGPUVirtualAddress());           // [1] Camera         (VS, b1)
	commandList->SetGraphicsRootConstantBufferView(2, waterData);                               // [2] WaterData      (VS+PS, b2)
	commandList->SetGraphicsRootConstantBufferView(3, camera.GetGPUVirtualAddressForPS());      // [3] CameraForPS    (PS, b1)
	commandList->SetGraphicsRootDescriptorTable(4, environmentSRV);                             // [4] 空の画像       (PS, t0)
	commandList->SetGraphicsRootDescriptorTable(5, normalSRV);                                  // [5] 法線マップ     (PS, t1)
	commandList->SetGraphicsRootDescriptorTable(6, reflectionSRV);                              // [6] 反射の画像     (PS, t2)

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
		ImGui::DragFloat("Reflection Distortion", &params.reflectionDistortion, 0.001f, 0.0f, 0.3f);
	}
	ImGui::PopID();
#endif
}

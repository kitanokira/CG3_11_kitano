#include "Material.h"
#include "Graphics/DirectXCommon.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void Material::Initialize() {
    CreateConstBuffer();
    Map();
    uvTransform_ = MakeIdentity4x4();
    uvTransformParameter_.scale = { 1.0f,1.0f,1.0f };
    uvTransformParameter_.rotate = { 0.0f,0.0f,0.0f };
    uvTransformParameter_.translate = { 0.0f,0.0f,0.0f };
   
    //デフォルト値を最初にGPUへ書き込んでおく
    constMap_->color = color_;
    constMap_->lightingMode = static_cast<int32_t>(lightingMode_);
	constMap_->shininess = shininess_;
	constMap_->specularColor = specularColor_;
	constMap_->reflectivity = reflectivity_;
    constMap_->uvTransform = uvTransform_;
}

void Material::CreateConstBuffer() {
    constBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(MaterialData));
}

void Material::Map() {
    constBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&constMap_));
}

void Material::TransferData() {
    constMap_->color = color_;
    constMap_->lightingMode = static_cast<int32_t>(lightingMode_);
    constMap_->uvTransform = uvTransform_;
	constMap_->shininess = shininess_;
	constMap_->specularColor = specularColor_;
	constMap_->reflectivity = reflectivity_;
}

void Material::DrawImGui([[maybe_unused]] const char* label) {
#ifdef USE_IMGUI
	
	ImGui::PushID(this);

	if (ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {

		// UVTransform
		bool uvChanged = false;
		Transform uv = uvTransformParameter_;
		if (ImGui::DragFloat2("UVTranslate", &uv.translate.x, 0.01f)) uvChanged = true;
		if (ImGui::DragFloat("UVRotate", &uv.rotate.z, 0.01f)) uvChanged = true;
		if (ImGui::DragFloat2("UVScale", &uv.scale.x, 0.01f)) uvChanged = true;
		if (uvChanged) {
			SetUVTransform(uv);
		}

		// Color
		Vector4 color = color_;
		if (ImGui::ColorEdit4("color", &color.x)) {
			SetColor(color);
		}

		// LightingMode
		static const char* kLightingModeNames[] = { "None", "Lambert", "HalfLambert" };
		int lightingMode = static_cast<int>(lightingMode_);
		if (ImGui::Combo("Lighting", &lightingMode, kLightingModeNames, IM_ARRAYSIZE(kLightingModeNames))) {
			SetLightingMode(static_cast<LightingMode>(lightingMode));
		}

		// Shininess(Specularの鋭さ)
		float shininess = shininess_;
		if (ImGui::SliderFloat("Shininess", &shininess, 1.0f, 100.0f)) {
			SetShininess(shininess);
		}

		Vector3 specularColor = specularColor_;
		if (ImGui::ColorEdit3("SpecularColor", &specularColor.x)) {
			SetSpecularColor(specularColor);
		}

		// Reflectivity(環境マッピング。空の映り込みの強さ)
		float reflectivity = reflectivity_;
		if (ImGui::SliderFloat("Reflectivity", &reflectivity, 0.0f, 1.0f)) {
			SetReflectivity(reflectivity);
		}

	}

	ImGui::PopID();
#endif
}
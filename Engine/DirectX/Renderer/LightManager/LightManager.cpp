#include"LightManager.h"
#include"../../D3D12ResourceUtils.h"

using namespace DX12Util;

void LightManager::Initialize(ID3D12Device* device) {
	//ライトリソース作成
	directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData_->intensity = 1.0f;
}

void LightManager::SetDirectionalLight(
	const Vector4& color,
	const Vector3& direction,
	float intensity) {
	//値をセット
	directionalLightData_->color = color;
	directionalLightData_->direction = direction;
	directionalLightData_->intensity = intensity;
}

void LightManager::Bind(ID3D12GraphicsCommandList* commandList) {
	commandList->SetGraphicsRootConstantBufferView(
		3,
		directionalLightResource_->GetGPUVirtualAddress());
}
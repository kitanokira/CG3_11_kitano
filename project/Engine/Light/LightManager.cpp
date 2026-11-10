#include"LightManager.h"
#include"Graphics/DirectXCommon.h"
#include"Graphics/TextureManager.h"

std::unique_ptr<LightManager> LightManager::sInstance_ = nullptr;

LightManager* LightManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<LightManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void LightManager::Terminate() {
	sInstance_.reset(); // ここで確実にComPtr達が解放される
}

void LightManager::Initialize() {
	//ライトリソース作成
	directionalLightResource_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(DirectionalLight));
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
		4,
		directionalLightResource_->GetGPUVirtualAddress());

	// 環境マップ (PS, t1)。未設定のときは、白い1x1を渡す
	// (ルートシグネチャに枠を作ったので、何かを入れておく必要がある。見た目には影響しない)
	// 白い1x1はLightManager::Initializeより後に作られるので、ここ(Bindのとき)で取りに行く
	TextureManager* textureManager = TextureManager::GetInstance();
	commandList->SetGraphicsRootDescriptorTable(6,
		environmentTextureHandle_ >= 0
			? textureManager->GetSRVHandle(static_cast<uint32_t>(environmentTextureHandle_))
			: textureManager->GetWhiteTextureSRVHandle());
}
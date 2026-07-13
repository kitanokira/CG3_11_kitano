#include "Material.h"
#include "../DirectX/Renderer/DirectXCommon.h"
void Material::Initialize() {
    CreateConstBuffer();
    Map();
    uvTransform_ = MakeIdentity4x4();
   
    //デフォルト値を最初にGPUへ書き込んでおく
    constMap_->color = color_;
    constMap_->lightingMode = static_cast<int32_t>(lightingMode_);
    constMap_->padding[0] = 0.0f;
    constMap_->padding[1] = 0.0f;
    constMap_->padding[2] = 0.0f;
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
}
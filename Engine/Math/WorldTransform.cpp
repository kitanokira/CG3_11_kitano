#include "WorldTransform.h"
#include"../DirectX/Renderer/DirectXCommon.h"

void WorldTransform::Initialize() {
    CreateConstBuffer();
    Map();
    matWorld_ = MakeIdentity4x4();
}

void WorldTransform::CreateConstBuffer() {
    constBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ConstBufferDataWorldTransform));
}

void WorldTransform::Map() {
    constBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&constMap_));
}

void WorldTransform::TransferMatrix() {
    // Scale * Rotate * Translate の順でアフィン変換行列を作成
    matWorld_ = MakeAffineMatrix(scale_, rotation_, translation_);

    // 親がいれば親のワールド行列を掛けて連結する
    if (parent_) {
        matWorld_ = Multiply(matWorld_, parent_->matWorld_);
    }

    // CBに書き込み(GPUへ転送)
    constMap_->world = matWorld_;
    constMap_->worldInverseTranspose = Transpose(Inverse(matWorld_));
}
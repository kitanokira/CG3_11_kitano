#include "WorldTransform.h"
#include"Graphics/DirectXCommon.h"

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

Matrix4x4 WorldTransform::CalcWorldMatrix() const {
    Matrix4x4 world = MakeAffineMatrix(scale_, rotation_, translation_);
    if (parent_) {
        world = Multiply(world, parent_->CalcWorldMatrix());
    }
    return world;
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
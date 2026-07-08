#include"ObjModel.h"
#include <cstring>
#include"../Renderer/Camera/Camera.h"
#include "../../Window/WindowConfig.h"
#include"../D3D12ResourceUtils.h"

using namespace DX12Util;

// ─── コンストラクタ ───
ObjModel::ObjModel(ID3D12Device* device, const std::string& directoryPath, const std::string& filename) {
    // OBJファイルを読み込む
    modelData_ = LoadObjFile(directoryPath, filename);
    vertexCount_ = static_cast<uint32_t>(modelData_.vertices.size());
    textureName_ = modelData_.material.textrueFilePath;

    VertexResource(device);
    WvpResource(device);
    MaterialResource(device);
}

// ─── デストラクタ ───
ObjModel::~ObjModel() {
    // すべてComPtrが自動で解放してくれるので何もしなくてOK
}

// ─── 頂点リソースの作成 ───
void ObjModel::VertexResource(ID3D12Device* device) {
    vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * vertexCount_);

    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = sizeof(VertexData) * vertexCount_;
    vertexBufferView_.StrideInBytes = sizeof(VertexData);

    // OBJから読んだ頂点データをそのままコピー
    VertexData* vertexData = nullptr;
    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
    std::memcpy(vertexData, modelData_.vertices.data(), sizeof(VertexData) * vertexCount_);
    vertexResource_->Unmap(0, nullptr);
}

// ─── WVP行列リソースの作成 ───
void ObjModel::WvpResource(ID3D12Device* device) {
    for (int i = 0; i < kMaxDrawCount; i++) {
        wvpResources_[i] = CreateBufferResource(device, sizeof(TransformationMatrix));
        wvpResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&wvpDatas_[i]));
        wvpDatas_[i]->WVP = MakeIdentity4x4();
        wvpDatas_[i]->World = MakeIdentity4x4();
    }
}

// ─── マテリアルリソースの作成 ───
void ObjModel::MaterialResource(ID3D12Device* device) {
    for (int i = 0; i < kMaxDrawCount; i++) {
        materialResources_[i] = CreateBufferResource(device, sizeof(Material));
        materialResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&materialDatas_[i]));
        materialDatas_[i]->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        materialDatas_[i]->lightingMode =
            static_cast<int32_t>(LightingMode::HalfLambert);
        materialDatas_[i]->uvTransform = MakeIdentity4x4();
    }
}

// ─── 更新処理 ───
void ObjModel::Update(const Transform& transform, const Camera& camera, int index) {
    Matrix4x4 worldMatrix      = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);

    wvpDatas_[index]->WVP   = Multiply(worldMatrix, Multiply(camera.GetViewMatrix(), camera.GetProjectionMatrix()));
    wvpDatas_[index]->World = worldMatrix;
}

// ─── 描画処理 ───
void ObjModel::Draw(ID3D12GraphicsCommandList* commandList, const Transform& transform, const Camera& camera, const Vector4& color, LightingMode lightingMode, int index) {

    Update(transform, camera,index);

    materialDatas_[index]->color = color;

    materialDatas_[index]->lightingMode =
        static_cast<int32_t>(lightingMode);

    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(1, wvpResources_[index]->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(0, materialResources_[index]->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, textureHandle_);
    commandList->DrawInstanced(vertexCount_, 1, 0, 0);

}
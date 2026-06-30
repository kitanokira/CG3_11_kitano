#include"ObjModel.h"
#include <cassert>
#include <cstring>
#include "../../Window/WindowConfig.h"

// ─── バッファ作成用のヘルパー関数 ───
static Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes) {
    D3D12_HEAP_PROPERTIES uploadHeapProperties{};
    uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;

    D3D12_RESOURCE_DESC resourceDesc{};
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resourceDesc.Width = sizeInBytes;
    resourceDesc.Height = 1;
    resourceDesc.DepthOrArraySize = 1;
    resourceDesc.MipLevels = 1;
    resourceDesc.Format = DXGI_FORMAT_UNKNOWN;
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
    HRESULT hr = device->CreateCommittedResource(
        &uploadHeapProperties,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&resource)
    );
    assert(SUCCEEDED(hr));
    return resource;
}

// ─── コンストラクタ ───
ObjModel::ObjModel(ID3D12Device* device, const std::string& directoryPath, const std::string& filename) {
    // OBJファイルを読み込む
    modelData_ = LoadObjFile(directoryPath, filename);
    vertexCount_ = static_cast<uint32_t>(modelData_.vertices.size());
    textureName_ = modelData_.material.textrueFilePath;

    VertexResource(device);
    WvpResource(device);
    MaterialResource(device);
    DirectionalLightResource(device);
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
        materialDatas_[i]->enableLighting = true;
        materialDatas_[i]->uvTransform = MakeIdentity4x4();
    }
}

// ─── ライトリソースの作成 ───
void ObjModel::DirectionalLightResource(ID3D12Device* device) {
    directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
    directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
    directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
    directionalLightData_->direction = { 0.0f, -1.0f, 0.0f };
    directionalLightData_->intensity = 1.0f;
}

void ObjModel::SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity) {
    directionalLightData_->color = color;
    directionalLightData_->direction = direction;
    directionalLightData_->intensity = intensity;
}

// ─── 更新処理 ───
void ObjModel::Update(const Transform& transform, const Transform& cameraTransform, int index) {
    Matrix4x4 worldMatrix      = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
    Matrix4x4 cameraMatrix     = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
    Matrix4x4 viewMatrix       = Inverse(cameraMatrix);
    Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);

    wvpDatas_[index]->WVP   = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
    wvpDatas_[index]->World = worldMatrix;
}

// ─── 描画処理 ───
void ObjModel::Draw(ID3D12GraphicsCommandList* commandList, const Transform& transform, const Transform& cameraTransform, const Vector4& color, int index) {

    Update(transform, cameraTransform,index);

    materialDatas_[index]->color = color;

    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(1, wvpResources_[index]->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(0, materialResources_[index]->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, textureHandle_);
    commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
    commandList->DrawInstanced(vertexCount_, 1, 0, 0);

}
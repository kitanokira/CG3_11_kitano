#include"Sphere.h"
#include <cassert>
#include <cmath>
#include"../../WIndow/WindowConfig.h"

// ─── バッファ作成用のヘルパー関数 ───
static ID3D12Resource* CreateBufferResource(ID3D12Device* device, size_t sizeInBytes) {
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

	ID3D12Resource* resource = nullptr;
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

Sphere::Sphere(ID3D12Device* device) {
	VertexResource(device);
	WvpResource(device);
	MaterialResource(device);
	DirectionalLightResource(device);
}

Sphere::~Sphere() {
	if (vertexResource_)  vertexResource_->Release();
	if (directionalLightResource_) directionalLightResource_->Release();
	for (int i = 0; i < kMaxDrawCount; i++) {
		if (wvpResources_[i])     wvpResources_[i]->Release();
		if (materialResources_[i]) materialResources_[i]->Release();
	}
}


// ─── 行列リソースの作成 ───
void Sphere::WvpResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		wvpResources_[i] = CreateBufferResource(device, sizeof(TransformationMatrix));
		wvpResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&wvpDatas_[i]));
		wvpDatas_[i]->WVP = MakeIdentity4x4();
	}
}

// ─── マテリアルリソースの作成 ───
void Sphere::MaterialResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		// Vector4（色データ）1個分のバッファを作る
		materialResources_[i] = CreateBufferResource(device, sizeof(Material));
		materialResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&materialDatas_[i]));
		materialDatas_[i]->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // 初期値は白
		materialDatas_[i]->enableLighting = true;
	}
}

// ─── DirectionalLightリソースの作成 ───
void Sphere::DirectionalLightResource(ID3D12Device* device) {
	directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));
	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData_->intensity = 1.0f;
}

void Sphere::SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity) {
	directionalLightData_->color = color;
	directionalLightData_->direction = direction;
	directionalLightData_->intensity = intensity;
}

// ───Vertexリソースの作成 ───
void Sphere::VertexResource(ID3D12Device* device) {
	vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * kVertexCount);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * kVertexCount;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	const float pi = 3.14159265358979f;
	const float kLonEvery = pi * 2.0f / float(kSubdivision); // 経度1分の角度
	const float kLatEvery = pi / float(kSubdivision);         // 緯度1分の角度

	//緯度の方向に分割
	for (uint32_t latIndex = 0; latIndex < kSubdivision; ++latIndex) {
		float lat = -pi / 2.0f + kLatEvery * latIndex; // θ

		//経度の方向に分割しながら線を描く
		for (uint32_t lonIndex = 0; lonIndex < kSubdivision; ++lonIndex) {
			float lon = lonIndex * kLonEvery; // φ

			uint32_t start = (latIndex * kSubdivision + lonIndex) * 6;

			// texcoord
			float u = float(lonIndex) / float(kSubdivision);
			float v = 1.0f - float(latIndex) / float(kSubdivision);

			// a
			vertexData[start + 0].position = { cos(lat) * cos(lon), sin(lat), cos(lat) * sin(lon), 1.0f };
			vertexData[start + 0].texcoord = { u, v };
			vertexData[start + 0].normal = { cos(lat) * cos(lon), sin(lat), cos(lat) * sin(lon) };
			// b
			vertexData[start + 1].position = { cos(lat + kLatEvery) * cos(lon), sin(lat + kLatEvery), cos(lat + kLatEvery) * sin(lon), 1.0f };
			vertexData[start + 1].texcoord = { u, v - 1.0f / float(kSubdivision) };
			vertexData[start + 1].normal = { cos(lat + kLatEvery) * cos(lon), sin(lat + kLatEvery), cos(lat + kLatEvery) * sin(lon) };
			// c
			vertexData[start + 2].position = { cos(lat) * cos(lon + kLonEvery), sin(lat), cos(lat) * sin(lon + kLonEvery), 1.0f };
			vertexData[start + 2].texcoord = { u + 1.0f / float(kSubdivision), v };
			vertexData[start + 2].normal = { cos(lat) * cos(lon + kLonEvery), sin(lat), cos(lat) * sin(lon + kLonEvery) };
			// c (2枚目)
			vertexData[start + 3] = vertexData[start + 2];
			// b (2枚目)
			vertexData[start + 4] = vertexData[start + 1];
			// d
			vertexData[start + 5].position = { cos(lat + kLatEvery) * cos(lon + kLonEvery), sin(lat + kLatEvery), cos(lat + kLatEvery) * sin(lon + kLonEvery), 1.0f };
			vertexData[start + 5].texcoord = { u + 1.0f / float(kSubdivision), v - 1.0f / float(kSubdivision) };
			vertexData[start + 5].normal = { cos(lat + kLatEvery) * cos(lon + kLonEvery), sin(lat + kLatEvery), cos(lat + kLatEvery) * sin(lon + kLonEvery) };
		}
	}
}

// ─── 更新処理 ───
void Sphere::Update(const Transform& transform, const Transform& cameraTransform, int index) {
	// 行列の再計算と書き込み
	Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	Matrix4x4 viewMatrix = Inverse(cameraMatrix);
	Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);

	//GPU上のバッファ（にMapされたメモリ）を直接書き換える
	wvpDatas_[index]->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
	wvpDatas_[index]->World = worldMatrix;

}


void Sphere::Draw(ID3D12GraphicsCommandList* commandList, const Vector4& color, int index) {
	materialDatas_[index]->color = color;

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(1, wvpResources_[index]->GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(0, materialResources_[index]->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(2, textureHandle_);
	commandList->SetGraphicsRootConstantBufferView(3, directionalLightResource_->GetGPUVirtualAddress());
	commandList->DrawInstanced(kVertexCount, 1, 0, 0);
}
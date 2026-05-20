#pragma once
#include <string>
#include <d3d12.h>
#include <DirectXTex/DirectXTex.h>

class TextureManager
{
public:
	TextureManager();
	~TextureManager();

	//Textureデータを読む
	static DirectX::ScratchImage LoadTexture(const std::string& filePath);

	//TextureResourceを作る
	static ID3D12Resource* CreateTextureResource(
		ID3D12Device* device,
		const DirectX::TexMetadata& metadata
	);

	//TextureResourceにデータを転送する
	static void UploadTextureData(
		ID3D12Resource* texture,
		const DirectX::ScratchImage& mipImages
	);

	//SRVを作成する
	static D3D12_GPU_DESCRIPTOR_HANDLE CreateSRV(
		ID3D12Device* device,
		ID3D12DescriptorHeap* srvDescriptorHeap,
		ID3D12Resource* textureResource,
		const DirectX::TexMetadata& metadata
	);

};


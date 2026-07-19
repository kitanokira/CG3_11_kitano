#pragma once
#include <d3d12.h>
#include <stdint.h>
#include <wrl.h>
#include "../../../Math/WorldTransform.h"
#include "../../../Math/Material.h"

class Camera; // 前方宣言

class Sphere
{
public:
	Sphere();
	~Sphere();

	/// <summary>
	/// デフォルトテクスチャの設定(初期化時に呼ぶ、Draw時にテクスチャ省略した場合に使われる)
	/// </summary>
	void SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle) {
		defaultTextureSrvHandleGPU_ = srvHandle;
	}

	/// <summary>
	/// 描画
	/// </summary>
	/// <param name="worldTransform">ワールドトランスフォーム(必須)</param>
	/// <param name="camera">カメラ(必須)</param>
	/// <param name="material">マテリアル。省略時は白色・UV変換なしのデフォルトが使われる</param>
	/// <param name="textureHandle">テクスチャ。省略時はデフォルトテクスチャが使われる</param>
	void Draw(const WorldTransform& worldTransform, const Camera& camera,
		const Material* material = nullptr,
		const D3D12_GPU_DESCRIPTOR_HANDLE* textureHandle = nullptr);

private:
	void VertexResource();
	void IndexResource();

	//分割数
	static constexpr uint32_t kSubdivision = 16;
	static constexpr uint32_t kVertexCount = (kSubdivision + 1) * (kSubdivision + 1);
	static constexpr uint32_t kIndexCount = kSubdivision * kSubdivision * 6;

	// 頂点バッファ関連(全インスタンス共有、コンストラクタで1回だけ生成)
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// インデックスバッファ関連(全インスタンス共有、コンストラクタで1回だけ生成)
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	// デフォルトテクスチャ(Draw時に省略された場合に使われる)
	D3D12_GPU_DESCRIPTOR_HANDLE defaultTextureSrvHandleGPU_{};

	// デフォルトマテリアル(白色・UV変換なし。Draw時にmaterial省略された場合に使われる)
	Material defaultMaterial_;
};
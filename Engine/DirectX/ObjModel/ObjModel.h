#pragma once
#include <d3d12.h>
#include <string>
#include <wrl.h>
#include "../../Math/WorldTransform.h"
#include "../../Math/Material.h"
#include "Loader/ObjLoader.h"

class Camera;

class ObjModel
{
public:
	/// <summary>
	/// OBJファイルを読み込んでモデルを生成する(KamataEngineのCreateFromOBJ相当)
	/// </summary>
	/// <param name="directoryPath">ディレクトリパス</param>
	/// <param name="filename">ファイル名</param>
	static ObjModel* CreateFromOBJ(const std::string& directoryPath, const std::string& filename);

	~ObjModel();

	/// <summary>
	/// 描画
	/// </summary>
	/// <param name="worldTransform">ワールドトランスフォーム(必須)</param>
	/// <param name="camera">カメラ(必須)</param>
	/// <param name="material">マテリアル。省略時は白色・UV変換なしのデフォルトが使われる</param>
	void Draw(const WorldTransform& worldTransform, const Camera& camera,
		const Material* material = nullptr);

	/// <summary>
	/// 描画（テクスチャ差し替え）
	/// </summary>
	/// <param name="worldTransform">ワールドトランスフォーム(必須)</param>
	/// <param name="camera">カメラ(必須)</param>
	/// <param name="textureHandle">差し替えたいテクスチャのSRVハンドル</param>
	/// <param name="material">マテリアル。省略時は白色・UV変換なしのデフォルトが使われる</param>
	void Draw(const WorldTransform& worldTransform, const Camera& camera,
		int textureHandle = -1,
		const Material* material = nullptr);

	std::string GetTextureName() const {
		return textureName_;
	}



private:
	ObjModel() = default;
	static constexpr int kMaxDrawCount = 128;

	void Initialize(const std::string& directoryPath, const std::string& filename);

	void DrawInternal(const WorldTransform& worldTransform, const Camera& camera,
		int textureHandle, const Material* material);

	void VertexResource();


	// OBJから読んだデータ
	ModelData modelData_;
	uint32_t vertexCount_ = 0;
	std::string textureName_;

	// モデル自身が持つデフォルトテクスチャ(.objに紐づくテクスチャ、CreateFromOBJ時に自動ロード)
	D3D12_GPU_DESCRIPTOR_HANDLE defaultTextureSrvHandleGPU_{};

	// 頂点バッファ関連(全インスタンス共有、1回だけ生成)
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// デフォルトマテリアル(白色・UV変換なし。material省略時に使われる)
	Material defaultMaterial_;

};


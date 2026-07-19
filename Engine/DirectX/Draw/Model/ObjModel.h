#pragma once
#include <d3d12.h>
#include <string>
#include <wrl.h>
#include "../../../Math/WorldTransform.h"
#include "../../../Math/Material.h"
#include "ObjLoader.h"

class Camera;



struct Mesh
{
	uint32_t vertexCount = 0;

	std::string textureName;

	// OBJ本来のテクスチャ
	D3D12_GPU_DESCRIPTOR_HANDLE defaultTextureHandle{};
	// 現在描画に使うテクスチャ
	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle{};

	Material material;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
};

class ObjModel
{
public:

	/// <summary>
	/// メッシュを指定して任意のテクスチャに変更する
	/// </summary>
	/// <param name="meshIndex"></param>
	/// <param name="textureHandle"></param>
	void SetMeshTexture(uint32_t meshIndex,
		uint32_t textureHandle);

	/// <summary>
	/// メッシュを指定してテクスチャをもとに戻す
	/// </summary>
	/// <param name="meshIndex"></param>
	void ResetMeshTexture(uint32_t meshIndex);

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
		int textureHandle,
		const Material* material = nullptr);


	Mesh& GetMesh(uint32_t meshIndex);

	const Mesh& GetMesh(uint32_t meshIndex) const;

	uint32_t GetMeshCount() const;

	/// <summary>
	/// ImGuiで全MeshのMaterialを編集するUIを表示する
	/// </summary>
	/// <param name="label">ウィンドウ内で表示するツリー名(モデル名など)</param>
	void DrawImGui(WorldTransform& worldTransform, const char* label = "Model");


	/// <summary>
	/// ImGuiでテクスチャを切り替えるUIを表示する
	/// </summary>
	/// <param name="textureOptions">選択肢として出すテクスチャ(表示名, ハンドル)のリスト</param>
	void DrawTextureSwitchImGui(const std::vector<std::pair<std::string, uint32_t>>& textureOptions);
private:
	ObjModel() = default;
	static constexpr int kMaxDrawCount = 128;

	void Initialize(const std::string& directoryPath, const std::string& filename);

	void DrawInternal(const WorldTransform& worldTransform, const Camera& camera,
		int textureHandle, const Material* material);

	void CreateVertexResource(Mesh& mesh, const MeshData& meshData);


	// OBJから読んだデータ
	ModelData modelData_;

	std::vector<Mesh> meshes_;

	std::vector<int> textureSelectedIndex_;

};


#pragma once
#include <d3d12.h>
#include <memory>
#include <string>
#include <wrl.h>
#include "Math/WorldTransform.h"
#include "Math/Material.h"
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

	/// <summary>
	/// 1つのメッシュを、インスタンシングで描く(ModelBatcherから呼ばれる)
	/// 既存のDrawとは別。行列とMaterialは、N個ぶんを並べたバッファのアドレスで受け取る
	/// </summary>
	/// <param name="meshIndex">モデルの何番目のメッシュを描くか</param>
	/// <param name="transformAddress">並べた行列(N個)の、GPU上のアドレス</param>
	/// <param name="materialAddress">並べたMaterial(N個)の、GPU上のアドレス</param>
	/// <param name="camera">カメラ</param>
	/// <param name="textureHandle">差し替えるテクスチャ。-1なら、メッシュ自身のテクスチャを使う</param>
	/// <param name="instanceCount">何個描くか(Object3d.hlsliのMAX_INSTANCE以下)</param>
	void DrawMeshInstanced(uint32_t meshIndex,
		D3D12_GPU_VIRTUAL_ADDRESS transformAddress,
		D3D12_GPU_VIRTUAL_ADDRESS materialAddress,
		const Camera& camera, int textureHandle, uint32_t instanceCount);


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
public:
	// make_uniqueで作るための鍵(Passkey Idiom)。鍵を作れるのはModelManagerだけなので、ObjModelを作れるのもModelManagerだけ
	// (ModelManagerには「作ること」だけを許す。friend classと違い、ObjModelのprivateは見せない)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class ModelManager;
	};

	/// <summary>
	/// OBJファイルを読み込んで、モデルを作る(ModelManager::LoadModelから呼ばれる。使う側は、LoadModelを使う)
	/// 作ると同時に読み込むので、「作ったけど読み込んでいない」モデルはできない
	/// </summary>
	/// <param name="directoryPath">ディレクトリパス</param>
	/// <param name="filename">ファイル名</param>
	ObjModel(ConstructorKey, const std::string& directoryPath, const std::string& filename);

	// コピーできると、鍵がなくても make_unique<ObjModel>(*model) で、ModelManagerの外に複製が作れてしまうので禁止
	ObjModel(const ObjModel&) = delete;
	ObjModel& operator=(const ObjModel&) = delete;
	ObjModel(ObjModel&&) = delete;
	ObjModel& operator=(ObjModel&&) = delete;

private:
	// 持ち主はModelManager。借りた側が delete できないように、デストラクタはprivate
	~ObjModel();
	friend std::default_delete<ObjModel>; // ModelManagerが持つunique_ptrだけは、消せるようにする

	static constexpr int kMaxDrawCount = 128;

	void Initialize(const std::string& directoryPath, const std::string& filename);

	void DrawInternal(const WorldTransform& worldTransform, const Camera& camera,
		int textureHandle, const Material* material);

	void CreateVertexResource(Mesh& mesh, const MeshData& meshData);


	// (OBJから読んだ頂点データは、GPUに転送したら不要なので、Initializeの中だけで持つ)
	std::vector<Mesh> meshes_;

	std::vector<int> textureSelectedIndex_;

};


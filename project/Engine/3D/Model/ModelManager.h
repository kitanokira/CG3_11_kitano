#pragma once
#include "ObjModel.h"
#include <memory>
#include <string>
#include <unordered_map>

/// <summary>
/// 読み込んだモデルを、ファイルパスをキーにして1つだけ保管する(TextureManagerのモデル版)
/// 同じパスを何度読み込んでも、実際に読むのは最初の1回だけ。モデルの持ち主はここ(終了時にまとめて解放される)
/// </summary>
/// <remarks>
/// 返すポインタは「借りているだけ」。Engine::Finalizeまで有効。
/// モデルを作れるのも消せるのもModelManagerだけ(delete・コピー・ObjModelの直接作成は、コンパイルエラーになる)。
/// モデルは共有なので、モデル自身のMaterialを変えると、同じモデルを使う全員に効く。
/// 1つのObject3Dだけ変えたいときは、Object3D::CreateOwnMaterialを使う。
/// </remarks>
class ModelManager
{
public:
	static ModelManager* GetInstance();
	static void Terminate();

	/// <summary>
	/// モデルを読み込んで保管し、返す。読み込み済みなら、読み直さずに保管済みのモデルを返す
	/// 戻り値を使わなければ、「事前に登録だけしておく」使い方になる
	/// </summary>
	/// <param name="filePath">.objファイルのパス(例: "Engine/Resources/3D/suzanne.obj")</param>
	static ObjModel* LoadModel(const std::string& filePath);

	/// <summary>
	/// 保管済みのモデルを探す(読み込みはしない)
	/// </summary>
	/// <param name="filePath">LoadModelに渡したのと同じパス(書き方が多少違っても、同じものとして扱う)</param>
	/// <returns>見つからなければnullptr(Terminate後も、nullptr)</returns>
	static ObjModel* FindModel(const std::string& filePath);

private:
	static std::unique_ptr<ModelManager> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class ModelManager;
	};
	explicit ModelManager(ConstructorKey) {}

private:
	~ModelManager() = default;
	ModelManager(const ModelManager&) = delete;
	ModelManager& operator=(const ModelManager&) = delete;
	friend std::default_delete<ModelManager>; // unique_ptrがprivateデストラクタを呼べるようにする

	/// <summary>
	/// パスの書き方の揺れ("a/b.obj" と "a\\b.obj" と "./a/b.obj")を、同じ文字列にそろえる
	/// </summary>
	static std::string MakeKey(const std::string& filePath);

	// キー: そろえたファイルパス  値: モデル(持ち主はここ)
	std::unordered_map<std::string, std::unique_ptr<ObjModel>> models_;
};

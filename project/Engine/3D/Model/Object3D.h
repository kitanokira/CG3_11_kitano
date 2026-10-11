#pragma once
#include "Math/WorldTransform.h"
#include "Math/Material.h"
#include <memory>
#include <string>

class ObjModel;

/// <summary>
/// 3Dの1個の物体(将来のGameObjectの前身。Unityの Transform + MeshRenderer にあたる)
/// 作ると、エンジンの一覧(Object3DManager)に自動で登録され、毎フレーム自動で描かれる。
/// 壊れると(unique_ptrがスコープを抜けるなど)、自動で一覧から外れる。
/// プレイヤー側は、Draw()を書かず、transformやMaterialを変えるだけでよい。
/// </summary>
/// <remarks>
/// 一覧がポインタを持つので、コピーもムーブもできない。
/// ModelとMaterial(共有)は、持ち主ではない。このObject3Dより長く生きている必要がある。
/// Modelは、ModelManagerが持っている(Engine::Finalizeまで生きる)ので、気にしなくてよい。
/// Materialを外から登録するときは、Materialを、Object3Dより先に宣言すること(壊れる順は、宣言の逆)。
/// モデルがnullptrの間は、描かれない(見た目を持たないオブジェクト。UnityのEmpty GameObject)。
/// </remarks>
class Object3D
{
public:
	/// <param name="model">描くモデル(持ち主ではない)。省略すると、見た目を持たないオブジェクトになる</param>
	explicit Object3D(ObjModel* model = nullptr);
	~Object3D();

	Object3D(const Object3D&) = delete;
	Object3D& operator=(const Object3D&) = delete;
	Object3D(Object3D&&) = delete;
	Object3D& operator=(Object3D&&) = delete;

	// ── モデル ──

	/// <summary>
	/// モデルを差し替える(nullptrを渡すと、見た目なしになる)
	/// </summary>
	void SetModel(ObjModel* model);

	/// <summary>
	/// ファイルパスで、ModelManagerに登録済みのモデルを探して差し替える
	/// 未登録のパスだと、見た目なしになる(Debugでは止まって知らせる)。先にModelManager::LoadModelを呼ぶこと
	/// </summary>
	void SetModel(const std::string& filePath);

	ObjModel* GetModel() const {
		return model_;
	}

	// ── Material ──
	// 未登録(nullptr)なら、モデル自身のMaterial(メッシュごと)が使われる

	/// <summary>
	/// このObject3D専用のMaterialを作って登録する(既定値=白で始まる。1つだけ色やαを変えたいとき用)
	/// </summary>
	Material& CreateOwnMaterial();

	/// <summary>
	/// 外にあるMaterialのアドレスを登録する(コピーしない。複数のObject3Dで共有できる)
	/// 登録するMaterialは、Initialize済みで、このObject3Dより長く生きていること
	/// </summary>
	void SetMaterial(Material* material);

	/// <summary>
	/// 登録を外す(固有Materialは捨てる)。モデル自身のMaterialに戻る
	/// </summary>
	void ClearMaterial();

	/// <summary>
	/// 今使っているMaterial(なければnullptr)
	/// </summary>
	Material* GetMaterial() const {
		return material_;
	}

	// 位置・回転・拡大(毎フレームの行列の転送は、エンジンが自動で行う)
	WorldTransform transform;

	// falseの間は、描かない
	bool isVisible = true;

private:
	ObjModel* model_ = nullptr;

	// 今使うMaterial(nullptrなら、モデル自身のMaterialを使う)
	Material* material_ = nullptr;

	// CreateOwnMaterialで作った場合だけ、ここに実体がある(material_はここを指す)
	std::unique_ptr<Material> ownMaterial_;
};

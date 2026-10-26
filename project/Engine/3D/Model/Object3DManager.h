#pragma once
#include "ModelBatcher.h"
#include <memory>
#include <vector>

class Object3D;

/// <summary>
/// 作られたObject3Dの一覧を持ち、毎フレーム、全部をModelBatcherに「描いてほしい」と登録する
/// 持ち主ではない(一覧は、ポインタを持つだけ)。Object3Dの作成・破棄で、自動で出入りする
/// </summary>
class Object3DManager
{
public:
	static Object3DManager* GetInstance();
	static void Terminate();

	/// <summary>
	/// 一覧に加える(Object3Dのコンストラクタから呼ばれる)
	/// </summary>
	static void Register(Object3D* object);

	/// <summary>
	/// 一覧から外す(Object3Dのデストラクタから呼ばれる)
	/// Terminate後に呼ばれても、何もしない(終了時の破棄順で、落ちないように)
	/// </summary>
	static void Unregister(Object3D* object);

	/// <summary>
	/// 一覧の全Object3Dのワールド行列を、親 → 子の順で最新にする
	/// ゲームのUpdateの中で、親子のワールド座標(matWorld_)を読む前(当たり判定の前など)に呼ぶと、
	/// 1フレーム前ではなく、今のフレームの値が読める。呼ばなくても、描画の前にエンジンが必ず呼ぶ
	/// </summary>
	void UpdateTransforms();

	/// <summary>
	/// 一覧の全Object3Dを、ModelBatcherに登録する(Engine::EndFrameから、Flushの直前に呼ばれる)
	/// </summary>
	void SubmitAll();

private:
	static std::unique_ptr<Object3DManager> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class Object3DManager;
	};
	explicit Object3DManager(ConstructorKey) {}

private:
	~Object3DManager() = default;
	Object3DManager(const Object3DManager&) = delete;
	Object3DManager& operator=(const Object3DManager&) = delete;
	friend std::default_delete<Object3DManager>; // unique_ptrがprivateデストラクタを呼べるようにする

	/// <summary>
	/// Materialのα値から、描画の種類(queue)を自動で決める
	/// Materialが登録されていればそのα、なければモデルのメッシュのMaterialのどれかがα<1なら半透明
	/// </summary>
	static RenderQueue DecideQueue(const Object3D& object);

	std::vector<Object3D*> objects_;
};

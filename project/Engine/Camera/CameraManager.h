#pragma once
#include <memory>
#include <string>
#include <unordered_map>

class Camera;

/// <summary>
/// 名前を付けたカメラを登録しておき、「今使うカメラ(アクティブカメラ)」を切り替えるクラス
/// 持ち主ではない(登録するのはポインタだけ)。Cameraが壊れると、自動で登録から外れる。
/// </summary>
/// <remarks>
/// 使い方: Register("main", &camera) で登録 → SetActiveCamera("main") で切り替え。
/// 最初に登録したカメラは、自動でアクティブになる。
/// </remarks>
class CameraManager
{
public:
	static CameraManager* GetInstance();
	static void Terminate();

	/// <summary>
	/// 登録から外す(Cameraのデストラクタから呼ばれる)
	/// Terminate後に呼ばれても、何もしない(終了時の破棄順で、落ちないように)
	/// </summary>
	static void Unregister(Camera* camera);

	/// <summary>
	/// 名前を付けてカメラを登録する(持ち主ではない)
	/// 最初に登録したカメラは、アクティブカメラになる
	/// </summary>
	void Register(const std::string& name, Camera* camera);

	/// <summary>
	/// 名前で、アクティブカメラを切り替える
	/// 未登録の名前だと、Debugでは止まって知らせる(Releaseでは何もしない)
	/// </summary>
	void SetActiveCamera(const std::string& name);

	/// <summary>
	/// 今使うカメラ(1台も登録されていなければnullptr)
	/// </summary>
	const Camera* GetActiveCamera() const {
		return activeCamera_;
	}

	/// <summary>
	/// 登録されたカメラの一覧(名前 → カメラ)。読み取り専用
	/// RenderSystem が、描き先(RenderTexture)を持つカメラを探すのに使う。並び順は、決まっていない
	/// </summary>
	const std::unordered_map<std::string, Camera*>& GetCameras() const {
		return cameras_;
	}

private:
	static std::unique_ptr<CameraManager> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class CameraManager;
	};
	explicit CameraManager(ConstructorKey) {}

private:
	~CameraManager() = default;
	CameraManager(const CameraManager&) = delete;
	CameraManager& operator=(const CameraManager&) = delete;
	friend std::default_delete<CameraManager>; // unique_ptrがprivateデストラクタを呼べるようにする

	std::unordered_map<std::string, Camera*> cameras_;
	Camera* activeCamera_ = nullptr;
};

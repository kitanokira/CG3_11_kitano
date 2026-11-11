#pragma once
#include <memory>

class Camera;

/// <summary>
/// 描画の司令塔。毎フレームの EndFrame で、「視点」ごとに、登録された物を、決まった順番で描く
/// いまの視点は、画面を描くカメラ(CameraManager のアクティブカメラ)の1つだけ
/// 今後: 描き先が RenderTexture の視点(Camera::SetTargetTexture)、Renderable の自動登録、レイヤー
/// </summary>
class RenderSystem {
public:
	static RenderSystem* GetInstance();
	static void Terminate();

	/// <summary>
	/// 1フレーム分の描画を、まとめて行う(Engine::EndFrame から呼ぶ。ImGui と Present の前)
	/// </summary>
	void Render();

private:
	static std::unique_ptr<RenderSystem> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class RenderSystem;
	};
	explicit RenderSystem(ConstructorKey) {}

private:
	~RenderSystem() = default;
	RenderSystem(const RenderSystem&) = delete;
	RenderSystem& operator=(const RenderSystem&) = delete;
	friend std::default_delete<RenderSystem>; // unique_ptrがprivateデストラクタを呼べるようにする

	/// <summary>1つの視点(カメラ)から見える物を描く(3D → パーティクル)</summary>
	void RenderView(const Camera& camera);

	/// <summary>画面の上乗せを描く(2D → デバッグ線)。カメラを使わないので、画面だけに描く</summary>
	void RenderOverlay();
};

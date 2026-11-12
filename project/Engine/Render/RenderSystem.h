#pragma once
#include <memory>
#include <vector>
#include "Renderable.h"

class Camera;
class PlanarReflection;

/// <summary>
/// 描画の司令塔。毎フレームの EndFrame で、「視点」ごとに、登録された物を、決まった順番で描く
/// 視点は2種類: 描き先(Camera::SetTargetTexture)を持つカメラは、その RenderTexture に描く(先に描く)
///              画面を描くカメラ(CameraManager のアクティブカメラ)は、画面に描く
/// 物のレイヤーと、カメラの cullingMask で、視点ごとに、描く物を選ぶ(Renderable とデバッグ線。Object3D は、カリングのときに)
/// </summary>
class RenderSystem {
public:
	static RenderSystem* GetInstance();
	static void Terminate();

	/// <summary>
	/// 1フレーム分の描画を、まとめて行う(Engine::EndFrame から呼ぶ。ImGui と Present の前)
	/// </summary>
	void Render();

	/// <summary>Renderable を一覧に登録する(Renderable のコンストラクタが呼ぶ)。一覧は、持ち主ではない</summary>
	void Register(Renderable* renderable);

	/// <summary>一覧から外す(Renderable のデストラクタが呼ぶ)。Terminate済みなら、何もしない</summary>
	static void Unregister(Renderable* renderable);

	/// <summary>平面反射を名簿に載せる(PlanarReflection::Initialize が呼ぶ)。名簿は、持ち主ではない</summary>
	void RegisterReflection(PlanarReflection* reflection);

	/// <summary>名簿から外す(PlanarReflection のデストラクタが呼ぶ)。Terminate済みなら、何もしない</summary>
	static void UnregisterReflection(PlanarReflection* reflection);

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

	/// <summary>
	/// 1つの視点(カメラ)から見える物を描く(Renderable → 3D → パーティクル → デバッグ線)
	/// Renderable とデバッグ線は、カメラの cullingMask に、その物のレイヤーが入っているときだけ描く
	/// </summary>
	void RenderView(const Camera& camera);

	/// <summary>指定のフェーズの Renderable だけを、登録順に描く(isVisible が false の物は、飛ばす)</summary>
	void DrawRenderables(const Camera& camera, RenderPhase phase);

	/// <summary>画面の上乗せを描く(2D)。カメラを使わないので、画面だけに描く</summary>
	void RenderOverlay();

	std::vector<Renderable*> renderables_;   // 登録された物(持ち主ではない。登録順に描かれる)
	std::vector<PlanarReflection*> reflections_;   // 登録された平面反射(持ち主ではない。ほかのどの視点よりも先に描く)
};

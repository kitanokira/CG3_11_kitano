#pragma once
#include <memory>
#include <vector>
#include "Renderable.h"

class Camera;

/// <summary>
/// 描画の司令塔。毎フレームの EndFrame で、「視点」ごとに、登録された物を、決まった順番で描く
/// 視点は2種類: 描き先(Camera::SetTargetTexture)を持つカメラは、その RenderTexture に描く(先に描く)
///              画面を描くカメラ(CameraManager のアクティブカメラ)は、画面に描く
/// 今後: パーティクルの視点ごとのカメラ、レイヤー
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
	/// 1つの視点(カメラ)から見える物を描く(Renderable → 3D → パーティクル)
	/// </summary>
	/// <param name="drawParticles">パーティクルも描くか。パーティクルは、まだ、アクティブカメラ固定で描くので、画面用の視点だけ true にする</param>
	void RenderView(const Camera& camera, bool drawParticles);

	/// <summary>指定のフェーズの Renderable だけを、登録順に描く(isVisible が false の物は、飛ばす)</summary>
	void DrawRenderables(const Camera& camera, RenderPhase phase);

	/// <summary>画面の上乗せを描く(2D → デバッグ線)。カメラを使わないので、画面だけに描く</summary>
	void RenderOverlay();

	std::vector<Renderable*> renderables_;   // 登録された物(持ち主ではない。登録順に描かれる)
};

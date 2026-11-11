#pragma once
#include <Windows.h>
#include <string>
#include <type_traits>
#include <memory>

#include "Graphics/DirectXCommon.h"
#include"Camera/Camera.h"
#include"Camera/DebugCamera.h"
#include"Camera/CameraManager.h"
#include"Graphics/PipelineManager.h"
#include"Graphics/RenderTexture/RenderTexture.h"
#include"Render/Renderable.h"
#include"Light/LightManager.h"
#include"3D/Model/ObjModel.h"
#include"3D/Model/ModelBatcher.h"
#include"3D/Model/ModelManager.h"
#include "3D/Model/Object3DManager.h"
#include"3D/Model/Object3D.h"
#include "2D/Sprite.h"
#include"3D/Primitive/LineDrawer.h"
#include"3D/Particle/ParticleManager.h"
#include"3D/Particle/ParticleEmitter.h"
#include"3D/Sky/Skysphere.h"
#include"3D/Water/Water.h"
#include"Collision/Collision.h"
#include"Audio/SoundManager.h"
#include"Input/InputManager.h"
#include"Base/TimeManager.h"
#include "Math/Random.h"
#include"Game.h"
#include"Scene/SceneManager.h"


// 前方宣言（循環参照を防ぐ）
class Triangle;
class Sprite;
class Sphere;
class ImguiManager;

// エンジン共有リソースへの相対パスを組み立てる(作業フォルダ基準。exe の隣に Engine/Resources を置けば動く)
inline std::string GetEngineResourcePath(const std::string& relativePath) {
	return "Engine/Resources/" + relativePath;
}

class Engine
{
public:
	// インスタンス化を禁止(staticクラスとして使うため)
	Engine() = delete;
	~Engine() = delete;
	Engine(const Engine&) = delete;
	Engine& operator=(const Engine&) = delete;

	// 初期化
	static void Initialize(const wchar_t* title);


	// 終了処理（delete関係を全部ここでやる）
	static void Finalize();

	// 初期化 → ループ → 終了処理を、全部エンジンが持つ
	// T は Game を継承したクラス。使い方: Engine::Run<MyGame>(L"CG2");
	template <class T>
	static void Run(const wchar_t* title) {
		static_assert(std::is_base_of_v<Game, T>, "TはGameを継承してください");

		// 例外などで途中で抜けても、必ずFinalizeを呼ぶ見張り番
		struct FinalizeGuard {
			~FinalizeGuard() {
				Engine::Finalize();
			}
		};

		Initialize(title);
		FinalizeGuard guard;

		{
			T game; // Initializeの後に作る。このスコープを抜けると、Finalizeより先に解放される
			game.Start();

			while (ProcessMessage() && !game.IsEndRequest()) {
				BeginFrame();
				game.Update();
				game.Draw();
				EndFrame();
			}
		}
	}

	// メインループの実行判定（WinAppのメッセージ処理を身代わりする）
	static bool ProcessMessage();

	// フレームの前後処理
	static void BeginFrame();
	static void EndFrame();

	// ---- テクスチャ関連 ----
	// isSRGB: true=色の画像(既定) / false=数値の画像(法線マップなど。値をそのまま読む)
	static int LoadTexture(const std::string& filePath, bool isSRGB = true);

	// ---- 3D描画関連(Triangle/Sphereのみ。ObjModelは自分自身のDraw()を直接呼ぶ運用) ----
	static void DrawTriangle(const WorldTransform& worldTransform, const Camera& camera,
		const Material* material = nullptr, int textureHandle = -1);

	static void DrawSphere(const WorldTransform& worldTransform, const Camera& camera,
		const Material* material = nullptr, int textureHandle = -1);

	// ---- ライト関連 ----
	static void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity);

	// 環境マップ(空の画像)を設定する。textureHandle は LoadTexture の戻り値。-1 で解除
	static void SetEnvironmentMap(int textureHandle);
private:
	// エンジンが内部で使い回す「描画の仕組み」
	// unique_ptrで所有する(Finalizeでresetして解放する)
	static std::unique_ptr<Triangle> defaultTriangle_;
	static std::unique_ptr<Sphere> defaultSphere_;

	// ImGuiの管理(Engineだけが触るので、シングルトンではなくunique_ptrで所有する)
	static std::unique_ptr<ImguiManager> imguiManager_;
};
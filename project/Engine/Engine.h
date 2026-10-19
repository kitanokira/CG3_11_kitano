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
#include"Collision/Collision.h"
#include"Audio/SoundManager.h"
#include"Input/InputManager.h"
#include"Base/TimeManager.h"
#include "Math/Random.h"
#include"Game.h"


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

			while (ProcessMessage()) {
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
	static int LoadTexture(const std::string& filePath);

	// ---- 3D描画関連(Triangle/Sphereのみ。ObjModelは自分自身のDraw()を直接呼ぶ運用) ----
	static void DrawTriangle(const WorldTransform& worldTransform, const Camera& camera,
		const Material* material = nullptr, int textureHandle = -1);

	static void DrawSphere(const WorldTransform& worldTransform, const Camera& camera,
		const Material* material = nullptr, int textureHandle = -1);

	// ---- サウンド関連 ----
	//音声読み込み
	static int LoadSound(const std::string& filePath);
	/// 音声再生
	static void PlayAudio(int soundHandle, bool loopFlag = false, float volume = 1.0f, float pitch = 1.0f);
	//音声停止
	static void StopAudio(int soundHandle);
	//一時停止　(ResumeAUdioとセット使用)
	static void PauseAudio(int soundHandle);
	//一時停止から再開 (PauseAudioとセット使用)
	static void ResumeAudio(int soundHandle);

	// ---- ライト関連 ----
	static void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity);
private:
	// エンジンが内部で隠し持つシステム
	static SoundManager soundManager_;

	// エンジンが内部で使い回す「描画の仕組み」
	static Triangle* defaultTriangle_;
	static Sphere* defaultSphere_;

	// ImGuiの管理(Engineだけが触るので、シングルトンではなくunique_ptrで所有する)
	static std::unique_ptr<ImguiManager> imguiManager_;
};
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
	// 使い方: ゲーム開始前(Startなど)にLoadSoundで読み込んでハンドルを受け取り、鳴らしたいときにそのハンドルをPlayAudioに渡す
	//   int se = Engine::LoadSound(GetEngineResourcePath("sanpo.wav"));   // .wav / .mp3 が読める
	// 音声読み込み(重い処理なので、ゲーム中には呼ばないこと)。戻り値は、再生・停止などに使うハンドル
	static int LoadSound(const std::string& filePath);
	/// 音声再生(loopFlag:ループするか / volume:音量 0.0~1.0 / pitch:再生速度の倍率)
	/// 同じ音がまだ鳴っている間は、何もしない(多重再生の防止)
	static void PlayAudio(int soundHandle, bool loopFlag = false, float volume = 1.0f, float pitch = 1.0f);
	// 音声停止(次のPlayAudioは、最初から鳴る)
	static void StopAudio(int soundHandle);
	// 一時停止(ResumeAudioとセットで使用。止めた位置から再開できる)
	static void PauseAudio(int soundHandle);
	// 一時停止から再開(PauseAudioとセットで使用)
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
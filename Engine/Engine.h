#pragma once
#include <Windows.h>
#include <string>
#include <unordered_map>
#include "WIndow/WinApp/WinApp.h"

#include"Math/Transform.h"
#include"Math/Material.h"
#include"Math/WorldTransform.h"

#include "DirectX/Renderer/DirectXCommon.h"
#include "DirectX/Renderer/DXCManager/DXCManager.h"
#include"DirectX/Renderer/Camera/Camera.h"
#include"DirectX/Renderer/Camera/DebugCamera.h"
#include"DirectX/Renderer/PipelineManager/PipelineManager.h"
#include"DirectX/Renderer/LightManager/LightManager.h"
#include"DirectX/Draw/Model/ObjModel.h"
#include "DirectX/Draw/Sprite/Sprite.h"
#include"DirectX/Draw/Line/LineDrawer.h"
#include"DirectX/SoundManager/SoundManager.h"
#include"DirectX/InputManager/InputManager.h"


class Triangle;
class Sprite;
class Sphere;
// 前方宣言（循環参照を防ぐ）
class Triangle;
class Sprite;
class Sphere;

// エンジン共有リソースへの絶対パスを組み立てる
inline std::string GetEngineResourcePath(const std::string& relativePath) {
	return std::string(ENGINE_SOLUTION_DIR) + "Engine/Resources/" + relativePath;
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
	static WinApp* winApp_;
	static DXCManager* dxcManager_;
	static SoundManager soundManager_;

	// エンジンが内部で使い回す「描画の仕組み」
	static Triangle* defaultTriangle_;
	static Sphere* defaultSphere_;

};
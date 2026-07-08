#pragma once
#include <Windows.h>
#include <string>
#include <unordered_map>
#include "WIndow/WinApp/WinApp.h"
#include"Math/Transform.h"
#include "DirectX/Renderer/DirectXCommon.h"
#include "DirectX/Renderer/DXCManager/DXCManager.h"
#include"DirectX/ObjModel/ObjModel.h"
#include"DirectX/Renderer/PipelineManager/PipelineManager.h"
#include"DirectX/SoundManager/SoundManager.h"
#include"DirectX/InputManager/InputManager.h"
#include"DirectX/Renderer/Camera/Camera.h"
#include"DirectX/Renderer/Camera/DebugCamera.h"
#include"DirectX/Renderer/LightManager/LightManager.h"

// 前方宣言（循環参照を防ぐ）
class Triangle;
class Sprite;
class Sphere;

class Engine
{
public:
	Engine() = default;
	~Engine() = default;

	// 初期化（mainにあった呪文を全部ここに入れる）
	void Initialize(const wchar_t* title);


	// 終了処理（delete関係を全部ここでやる）
	void Finalize();

	// メインループの実行判定（WinAppのメッセージ処理を身代わりする）
	bool ProcessMessage();

	// フレームの前後処理
	void BeginFrame();
	void EndFrame();


	//Lightの調節した値を受け取る
	void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity);

	/*========
	Draw関数
	=========*/
	// 三角形を描画する
	void DrawTriangle(const Transform& transform, const Camera& camera, const Transform& uvTransform, const Vector4& color, int textureHandle, LightingMode lightingMode = LightingMode::HalfLambert);
	// スプライトを描画する
	void DrawSprite(const Transform& transform, const Transform& uvTransform, const Vector4& color, int textureHandle);

	// 球を描画する
	void DrawSphere(const Transform& transform, const Camera& camera, const Transform& uvTransform, const Vector4& color, int textureHandle, LightingMode lightingMode = LightingMode::HalfLambert);
	//任意のモデルを描画する
	void DrawObj(ObjModel* model, const Transform& transform, const Camera& camera, const Vector4& color, LightingMode lightingMode = LightingMode::HalfLambert);


	/*=========
	Load関数
	==========*/
	//objモデル構造体を作る
	ObjModel* LoadObj(const std::string& directoryPath, const std::string& filename);

	/// 画像ファイルを読み込み、ハンドルを返す
	int LoadTexture(const std::string& filePath);

	/// WAV音声読み込み
	int LoadSound(const std::string& filePath);

	/*========
	音声関数
	=========-*/
	/// 音声再生
	void PlayAudio(int soundHandle, bool loopFlag = false, float volume = 1.0f, float pitch = 1.0f);
	//音声停止
	void StopAudio(int soundHandle);
	//一時停止　(ResumeAUdioとセット使用)
	void PauseAudio(int soundHandle);
	//一時停止から再開 (PauseAudioとセット使用)
	void ResumeAudio(int soundHandle);


private:
	// エンジンが内部で隠し持つシステム
	WinApp* winApp_ = nullptr;
	DirectXCommon* dXCommon_ = nullptr;
	DXCManager* dxcManager_ = nullptr;
	PipelineManager pipelineManager_;
	SoundManager soundManager_;
	LightManager lightManager_;

	// エンジンが内部で使い回す「描画の仕組み」
	Triangle* defaultTriangle_ = nullptr;
	Sprite* defaultSprite_ = nullptr;
	Sphere* defaultSphere_ = nullptr;

	int triangleIndex_ = 0;
	int spriteIndex_ = 0;
	int sphereIndex_ = 0;
	std::unordered_map<ObjModel*, int> objDrawIndices_;
	// モデルごとに読み込んだテクスチャのハンドルを保持
	std::unordered_map<ObjModel*, int> objTextureHandles_;

};
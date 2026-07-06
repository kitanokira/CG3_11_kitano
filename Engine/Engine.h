#pragma once
#include <Windows.h>
#include <string>
#include <unordered_map>
#include "WIndow/WinApp/WinApp.h"
#include"Math/Transform.h"
#include "DirectX/DirectXCommon.h"
#include "DirectX/DXCManager/DXCManager.h"
#include"DirectX/ObjModel/ObjModel.h"
#include"DirectX/PipelineManager/PipelineManager.h"
#include"DirectX/SoundManager/SoundManager.h"
#include"DirectX/InputManager/InputManager.h"
#include"DirectX/Camera/Camera.h"
#include"DirectX/Camera/DebugCamera.h"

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
	void DrawTriangle(const Transform& transform, const Transform& cameraTransform, const Transform& uvTransform, const Vector4& color, int textureHandle);
	// スプライトを描画する
	void DrawSprite(const Transform& transform, const Transform& uvTransform, const Vector4& color, int textureHandle);

	// 球を描画する
	void DrawSphere(const Transform& transform, const Transform& cameraTransform, const Transform& uvTransform, const Vector4& color, int textureHandle);
	//任意のモデルを描画する
	void DrawObj(ObjModel* model, const Transform& transform, const Camera& camera, const Vector4& color);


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

	/*=========
	入力関数
	=========*/
	// ---- キーボード関連 ----
	bool IsKeyDown(BYTE keyNumber) const;
	bool IsKeyUp(BYTE keyNumber) const;
	bool IsKeyTrigger(BYTE keyNumber) const;
	bool IsKeyRelease(BYTE keyNumber) const;

	// ---- ゲームパッド関連(ボタン) ----
	bool IsPadButtonDown(WORD button) const;
	bool IsPadButtonTrigger(WORD button) const;
	bool IsPadButtonRelease(WORD button) const;

	// ---- ゲームパッド関連(トリガー: LT/RT) ----
	bool IsLeftTriggerDown(uint8_t threshold = 30) const;
	bool IsRightTriggerDown(uint8_t threshold = 30) const;
	BYTE GetLeftTriggerValue() const;
	BYTE GetRightTriggerValue() const;

	// ---- ゲームパッド関連(スティック) ----
	float GetLeftStickX(uint16_t deadZone = 8000) const;
	float GetLeftStickY(uint16_t deadZone = 8000) const;
	float GetRightStickX(uint16_t deadZone = 8000) const;
	float GetRightStickY(uint16_t deadZone = 8000) const;

private:
	// エンジンが内部で隠し持つシステム
	WinApp* winApp_ = nullptr;
	DirectXCommon* dXCommon_ = nullptr;
	DXCManager* dxcManager_ = nullptr;
	PipelineManager pipelineManager_;
	SoundManager soundManager_;
	InputManager* inputManager_ = nullptr;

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
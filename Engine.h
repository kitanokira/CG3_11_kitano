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

	/// 画像ファイルを読み込む
	void LoadTexture(const std::string& textureName, const std::string& filePath);

	//Lightの調節した値を受け取る
	void SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity);

	// 三角形を描画する
	void DrawTriangle(const Transform& transform, const Transform& cameraTransform, const Transform& uvTransform, const Vector4& color, const std::string& textureName);
	// スプライトを描画する
	void DrawSprite(const Transform& transform, const Transform& uvTransform, const Vector4& color, const std::string& textureName);

	// 球を描画する
	void DrawSphere(const Transform& transform, const Transform& cameraTransform, const Transform& uvTransform, const Vector4& color, const std::string& textureName);

	//objモデル構造体を作る
	ObjModel* LoadObj(const std::string& directoryPath, const std::string& filename);

	//任意のモデルを描画する
	void DrawObj(ObjModel* model, const Transform& transform, const Transform& cameraTransform, const Vector4& color);

private:
	// エンジンが内部で隠し持つシステム
	WinApp* winApp_ = nullptr;
	DirectXCommon* dXCommon_ = nullptr;
	DXCManager* dxcManager_ = nullptr;
	PipelineManager pipelineManager_;

	// エンジンが内部で使い回す「描画の仕組み」
	Triangle* defaultTriangle_ = nullptr;
	Sprite* defaultSprite_ = nullptr;
	Sphere* defaultSphere_ = nullptr;

	int triangleIndex_ = 0;
	int spriteIndex_ = 0;
	int sphereIndex_ = 0;
	std::unordered_map<ObjModel*, int> objDrawIndices_;

};
#include<Windows.h>
#include"WIndow/WinApp/WinApp.h"
#include"Utility/StringUtil.h"//Log
#include"DirectX/DirectXCommon.h"
#include"Dump/ExceptionHandler.h"
#include"DirectX/DXCManager/DXCManager.h"
#include"DirectX/Triangle/Triangle.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	SetExceptionHandler();

	// ログのディレクトリーを用意する
	std::filesystem::create_directory("logs");
	// 1. Windowsの初期化
	WinApp* winApp = new WinApp();
	winApp->Initialize(L"CG2");
	HWND hwnd = winApp->GetHwnd();

	// DirectX初期化
	DirectXCommon* directXCommon = new DirectXCommon();

	/*=====================
	  DXC初期化
	====================*/
	DXCManager* dxcManager = new DXCManager();
	Triangle* triangle = new Triangle(directXCommon->GetDevice(), dxcManager);
	directXCommon->Initializer(hwnd);

	/*==========
	変数の宣言
	===========*/
	Transform transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	Transform cameraTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-5.0f} };

	//ウィンドウのxボタンがおされるまでループ
	while (winApp->ProcessMessage()) {

		transform.rotate.y += 0.03f;
		Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
		Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
		Matrix4x4 viewMatrix = Inverse(cameraMatrix);
		Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);
		Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

		triangle->Update(worldMatrix);

		// 毎フレーム描画
		directXCommon->CommandList(triangle);
	}

	delete triangle;
	delete dxcManager;
	delete directXCommon;
	delete winApp;

	void ReportLiveObjects();

	return 0;
}
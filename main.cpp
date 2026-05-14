#include<Windows.h>
#include"WinApp.h"
#include"StringUtil.h"//Log
#include"DirectXCommon.h"
#include"ExceptionHandler.h"
#include"DXCManager.h"
#include"Triangle.h"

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


	//ウィンドウのxボタンがおされるまでループ
	while (winApp->ProcessMessage()) {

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
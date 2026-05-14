#include<Windows.h>
#include"WinApp.h"
#include"StringUtil.h"//Log
#include"DirectXCommon.h"
#include"ExceptionHandler.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	SetExceptionHandler();

	// ログのディレクトリーを用意する
	std::filesystem::create_directory("logs");
	// 1. Windowsの初期化
	WinApp* winApp = new WinApp();
	winApp->Initialize(L"CG2");

	// DirectX初期化
	DirectXCommon* directXCommon = new DirectXCommon();

	

	//ウィンドウのxボタンがおされるまでループ
	while (winApp->ProcessMessage()) {


	}

	delete directXCommon;
	delete winApp;

	return 0;
}
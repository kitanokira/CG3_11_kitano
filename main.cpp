#include<Windows.h>
#include"WinApp.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// 1. Windowsの初期化
	WinApp* winApp = new WinApp();
	winApp->Initialize(L"CG2");

	//ウィンドウのxボタンがおされるまでループ
	while (winApp->ProcessMessage()) {


	}

	delete winApp;

	return 0;
}
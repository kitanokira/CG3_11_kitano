#include<Windows.h>
#include<Engine.h>
#include "DemoGame.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<DemoGame>(L"CG3 test1");

	return 0;
}

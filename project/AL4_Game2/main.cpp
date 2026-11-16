#include<Windows.h>
#include<Engine.h>
#include "Scene/AL4Game2.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<AL4Game2>(L"AL4_二回目");

	return 0;
}
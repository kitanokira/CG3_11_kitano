#include <Windows.h>
#include <Engine.h>
#include"Game.h"


//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<AL4Game>(L"LE2A_11_キタノ_キラ_りんごのあめ");

	return 0;
}

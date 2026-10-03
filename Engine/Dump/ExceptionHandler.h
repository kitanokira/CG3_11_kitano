#pragma once
#include <Windows.h>
#include <dbgHelp.h>

#pragma comment(lib, "Dbghelp.lib")
// クラッシュハンドラ登録
void SetExceptionHandler();
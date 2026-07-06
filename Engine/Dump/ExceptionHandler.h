#pragma once
#include <Windows.h>
#include <dbgHelp.h>

#pragma comment(lib, "Dbghelp.lib")

static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception);

// クラッシュハンドラ登録
void SetExceptionHandler();
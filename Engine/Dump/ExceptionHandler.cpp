#include "ExceptionHandler.h"
#include<strsafe.h>

static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception);

void SetExceptionHandler() {
    SetUnhandledExceptionFilter(ExportDump);
}

static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception) {
    //時刻を取得して、時刻を名前に入れたファイルを作成。Dumpsディレクトリ以下に出力
    SYSTEMTIME time;
    GetLocalTime(&time);

    wchar_t filePath[MAX_PATH] = { 0 };

    // Dumpsフォルダ作成
    if (!CreateDirectory(L"./Dumps", nullptr)) {
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
    }

    StringCchPrintfW(filePath, MAX_PATH,
        L"./Dumps/%04d-%02d%02d-%02d%02d.dmp",
        time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
    HANDLE dumpFileHandle = CreateFile(
        filePath,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_WRITE | FILE_SHARE_READ,
        0, CREATE_ALWAYS,
        0, 0);

    if (dumpFileHandle == INVALID_HANDLE_VALUE) {
        return EXCEPTION_EXECUTE_HANDLER;
    }
    //processId(このexeのId)とクラッシュ(例外)の発生したthreadIdを取得
    DWORD processId = GetCurrentProcessId();
    DWORD threadId = GetCurrentThreadId();

    //認定情報を入力
    MINIDUMP_EXCEPTION_INFORMATION minidumpInformation{ 0 };
    minidumpInformation.ThreadId = threadId;
    minidumpInformation.ExceptionPointers = exception;
    minidumpInformation.ClientPointers = TRUE;
    //DUMPを出力。MiniDumpNormalは最低限の情報を出力するフラグ
    MiniDumpWriteDump(GetCurrentProcess(), processId, dumpFileHandle, MiniDumpNormal, &minidumpInformation, nullptr, nullptr);
    //他に関連づけられているSEH例外ハンドルがあれば実行。通常はプロセスを終了
    return EXCEPTION_EXECUTE_HANDLER;
}
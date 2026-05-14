#include "WinApp.h"
#include "WindowProc.h"
#include"WindowConfig.h"

void WinApp::Initialize(const wchar_t* title) {
    // 1. ウィンドウクラスの登録
    // ウィンドウプロシージャ
    wc_.lpfnWndProc = WindowProc;
    // ウィンドウクラス名
    wc_.lpszClassName = L"CG2WindowClass";
    // インスタンスハンドル
    wc_.hInstance = GetModuleHandle(nullptr);
    // カーソル
    wc_.hCursor = LoadCursor(nullptr, IDC_ARROW);
    // ウィンドウクラスを登録
    RegisterClass(&wc_);

    // 2. ウィンドウサイズを計算
    //ウィンドウサイズを表す構造体にクライアント領域を入れる
    RECT wrc = { 0, 0, kClientWidth, kClientHeight };
    //クライアント領域を元の実際のサイズにwrcを変更する
    AdjustWindowRect(&wrc, WS_OVERLAPPEDWINDOW, false);

    // 3. ウィンドウ生成
    hwnd_ = CreateWindow(
        wc_.lpszClassName,        // 利用するクラス名
        title,                  // タイトルバーの文字(なんでもいい)
        WS_OVERLAPPEDWINDOW,     // よく見るウィンドウスタイル
        CW_USEDEFAULT,           // 表示X座標(Windowsに任せる)
        CW_USEDEFAULT,           // 表示Y座標(WindowsOSに任せる)
        wrc.right - wrc.left,    // ウィンドウの横幅
        wrc.bottom - wrc.top,    // ウィンドウの縦幅
        nullptr,                 // 親ウィンドウハンドル
        nullptr,                 // メニューハンドル
        wc_.hInstance,            // インスタンスハンドル
        nullptr                  // オプション
    );

    ShowWindow(hwnd_, SW_SHOW);
}

bool WinApp::ProcessMessage() {
    MSG msg{};
    if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return msg.message != WM_QUIT;
}
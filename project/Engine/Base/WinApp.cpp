#include "WinApp.h"
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")
// ImGui使う
#ifdef USE_IMGUI
#include <imgui/imgui.h>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif

std::unique_ptr<WinApp> WinApp::sInstance_ = nullptr;

// ウィンドウプロシージャ
LRESULT  WinApp::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {

#ifdef USE_IMGUI
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
        return true;
    }
#endif

    //メッセージにおいて固有の処理を行う
    switch (msg) {
        //ウィンドウが破棄された
    case WM_DESTROY:
        //osに対して、アプリの終了を伝える
        PostQuitMessage(0);
        return 0;
    }

    // 標準のメッセージ処理を行う

    return DefWindowProc(hwnd, msg, wparam, lparam);
}

WinApp* WinApp::GetInstance() {
    if (sInstance_ == nullptr) {
        sInstance_ = std::make_unique<WinApp>(ConstructorKey());
    }
    return sInstance_.get();
}

void WinApp::Terminate() {
    sInstance_.reset();
}

void WinApp::Initialize(const wchar_t* title) {
    // システムタイマーの分解能を上げる(sleepの精度を上げてFPS固定を安定させる)
    timeBeginPeriod(1);

    // 1. ウィンドウクラスの登録
    // ウィンドウプロシージャ
    wc_.lpfnWndProc = WindowProc;
    // ウィンドウクラス名
    wc_.lpszClassName = L"EngineWindowClass";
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
    // キューが空になるまで、溜まったメッセージを全部処理する
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            return false; // 終了メッセージを見つけたらすぐ抜ける
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

void WinApp::TerminateWindow() {
    DestroyWindow(hwnd_);
    UnregisterClass(wc_.lpszClassName, wc_.hInstance);
}
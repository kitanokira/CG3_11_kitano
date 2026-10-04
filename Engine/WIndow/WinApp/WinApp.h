#pragma once
#include <Windows.h>
#include <cstdint>

class WinApp {
public:
	// インスタンス化を禁止(staticクラスとして使うため)
	WinApp() = default;
	~WinApp() = default;
	WinApp(const WinApp&) = delete;
	WinApp& operator=(const WinApp&) = delete;

    // ウィンドウプロシージャの宣言
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
public:
    // 初期化（ウィンドウの生成まで行う）
    void Initialize(const wchar_t* title);

    // メッセージのチェック（ループで使う）
    bool ProcessMessage();

    // ゲッター
    HWND GetHwnd() const {
        return hwnd_;
    }

    HINSTANCE GetHInstance() const {
        return wc_.hInstance;
    }

private:
    HWND hwnd_ = nullptr;
    WNDCLASS wc_{};
    //クライアント領域サイズ
    static constexpr int32_t kClientWidth = 1280;
    static constexpr int32_t kClientHeight = 720;
};
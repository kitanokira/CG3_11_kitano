#pragma once
#include <Windows.h>
#include <cstdint>
#include"../WindowConfig.h"

class WinApp {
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
    WNDCLASS wc_ = {};
};
#pragma once
#include <Windows.h>
#include <cstdint>
#include <memory>

class WinApp {
public:
    // ウィンドウプロシージャの宣言
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    // インスタンスの取得
    static WinApp* GetInstance();
	//終了処理（シングルトンのインスタンスを破棄する）
    static void Terminate();
public:
    // 初期化（ウィンドウの生成まで行う）
    void Initialize(const wchar_t* title);

    // メッセージのチェック（ループで使う）
    bool ProcessMessage();

    void TerminateWindow();

    // ゲッター
    HWND GetHwnd() const {
        return hwnd_;
    }

    HINSTANCE GetHInstance() const {
        return wc_.hInstance;
    }
    int32_t GetClientWidth() const {
        return kClientWidth;
    }
    int32_t GetClientHeight() const {
        return kClientHeight;
    }

public:
    // make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class WinApp;
    };
    explicit WinApp(ConstructorKey) {}

private:
    ~WinApp() = default;
    WinApp(const WinApp&) = delete;
    WinApp& operator=(const WinApp&) = delete;
    friend std::default_delete<WinApp>;

    static std::unique_ptr<WinApp> sInstance_;

private:
    HWND hwnd_ = nullptr;
    WNDCLASS wc_{};
    //クライアント領域サイズ
    static constexpr int32_t kClientWidth = 1280;
    static constexpr int32_t kClientHeight = 720;
};
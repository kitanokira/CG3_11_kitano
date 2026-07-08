#pragma once
#include <Windows.h>
#include <wrl/client.h>
#include <memory>

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

#include "Keyboard/Keyboard.h"
#include "Mouse/Mouse.h"
#include "GamePad/GamePad.h"
class Input
{
public:
	// インスタンス化を禁止(staticクラスとして使うため)
	Input() = delete;
	~Input() = delete;
	Input(const Input&) = delete;
	Input& operator=(const Input&) = delete;

	static void Initialize(HWND hWnd);
	static void Update();

	// ---- キーボード関連 ----
	static bool IsKeyDown(BYTE keyNumber);
	static bool IsKeyUp(BYTE keyNumber);
	static bool IsKeyTrigger(BYTE keyNumber);
	static bool IsKeyRelease(BYTE keyNumber);

	// ---- ゲームパッド関連(ボタン) ----
	static bool IsPadButtonDown(WORD button);
	static bool IsPadButtonTrigger(WORD button);
	static bool IsPadButtonRelease(WORD button);

	// ---- ゲームパッド関連(トリガー: LT/RT) ----
	static bool IsLeftTriggerDown(uint8_t threshold = 30);
	static bool IsRightTriggerDown(uint8_t threshold = 30);
	static BYTE GetLeftTriggerValue();
	static BYTE GetRightTriggerValue();

	// ---- ゲームパッド関連(スティック) ----
	static float GetLeftStickX(uint16_t deadZone = 8000);
	static float GetLeftStickY(uint16_t deadZone = 8000);
	static float GetRightStickX(uint16_t deadZone = 8000);
	static float GetRightStickY(uint16_t deadZone = 8000);

	// ---- ゲームパッド関連(生データ) ----
	static bool GetPadState(XINPUT_STATE& out);
	static bool GetPadPreviousState(XINPUT_STATE& out);

	// ---- マウス関連 ----
	static bool IsPressMouse(int32_t mouseNumber);
	static bool IsTriggerMouse(int32_t buttonNumber);
	static MouseMove GetMouseMove();
	static int32_t GetWheel();

private:
	HWND m_hWnd;
	static ComPtr<IDirectInput8> s_directInput;
	static std::unique_ptr<Keyboard> s_keyboard;
	static std::unique_ptr<Mouse> s_mouse;
	static std::unique_ptr<GamePad> s_gamePad;
};
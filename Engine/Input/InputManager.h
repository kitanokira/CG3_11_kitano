#pragma once
#include <Windows.h>
#include <wrl/client.h>
#include <memory>

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

#include "Input/Keyboard/Keyboard.h"
#include "Input/Mouse/Mouse.h"
#include "Input/GamePad/GamePad.h"

// ─────────────────────────────
// XInputボタン定数 早見表(WORD button に渡す値)
// ─────────────────────────────
// XINPUT_GAMEPAD_DPAD_UP          0x0001  十字キー上
// XINPUT_GAMEPAD_DPAD_DOWN        0x0002  十字キー下
// XINPUT_GAMEPAD_DPAD_LEFT        0x0004  十字キー左
// XINPUT_GAMEPAD_DPAD_RIGHT       0x0008  十字キー右
// XINPUT_GAMEPAD_START            0x0010  START
// XINPUT_GAMEPAD_BACK             0x0020  BACK/SELECT
// XINPUT_GAMEPAD_LEFT_THUMB       0x0040  左スティック押し込み(L3)
// XINPUT_GAMEPAD_RIGHT_THUMB      0x0080  右スティック押し込み(R3)
// XINPUT_GAMEPAD_LEFT_SHOULDER    0x0100  LB
// XINPUT_GAMEPAD_RIGHT_SHOULDER   0x0200  RB
// XINPUT_GAMEPAD_A                0x1000  A
// XINPUT_GAMEPAD_B                0x2000  B
// XINPUT_GAMEPAD_X                0x4000  X
// XINPUT_GAMEPAD_Y                0x8000  Y

// 前方宣言(ヘッダ側ではWinApp.hを読み込まずに済ませる)
class WinApp;

class Input
{
public:
	// インスタンス化を禁止(staticクラスとして使うため)
	Input() = delete;
	~Input() = delete;
	Input(const Input&) = delete;
	Input& operator=(const Input&) = delete;

	static void Initialize(WinApp* winApp);
	static void Update();

	// ---- キーボード関連 ----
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
	static ComPtr<IDirectInput8> s_directInput;
	static std::unique_ptr<Keyboard> s_keyboard;
	static std::unique_ptr<Mouse> s_mouse;
	static std::unique_ptr<GamePad> s_gamePad;
};
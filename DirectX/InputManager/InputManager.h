#pragma once
#include "Keyboard/Keyboard.h"
#include"GamePad/GaemPad.h"

class InputManager
{
public:
	InputManager(HWND hWnd)
		: m_keyboard(hWnd)
		, m_gamePad(0) {
	}

	void Initialize() {
		m_keyboard.Initialize();
		m_gamePad.Initialize();
	}

	void Update() {
		m_keyboard.Update();
		m_gamePad.Update();
	}

	// ---- キーボード関連 ----
	bool IsKeyDown(BYTE keyNumber) const {
		return m_keyboard.IsKeyDown(keyNumber);
	}

	bool IsKeyUp(BYTE keyNumber) const {
		return m_keyboard.IsKeyUp(keyNumber);
	}

	bool IsKeyTrigger(BYTE keyNumber) const {
		return m_keyboard.IsKeyTrigger(keyNumber);
	}

	bool IsKeyRelease(BYTE keyNumber) const {
		return m_keyboard.IsKeyRelease(keyNumber);
	}

	// ---- ゲームパッド関連(ボタン) ----
	bool IsPadButtonDown(WORD button) const {
		return m_gamePad.IsButtonDown(button);
	}
	bool IsPadButtonTrigger(WORD button) const {
		return m_gamePad.IsButtonTrigger(button);
	}
	bool IsPadButtonRelease(WORD button) const {
		return m_gamePad.IsButtonRelease(button);
	}

	// ---- ゲームパッド関連(トリガー: LT/RT) ----
	bool IsLeftTriggerDown(BYTE threshold = 30) const {
		return m_gamePad.IsLeftTriggerDown(threshold);
	}
	bool IsRightTriggerDown(BYTE threshold = 30) const {
		return m_gamePad.IsRightTriggerDown(threshold);
	}
	BYTE GetLeftTriggerValue() const {
		return m_gamePad.GetLeftTriggerValue();
	}
	BYTE GetRightTriggerValue() const {
		return m_gamePad.GetRightTriggerValue();
	}

	// ---- ゲームパッド関連(スティック) ----
	float GetLeftStickX(SHORT deadZone = 8000) const {
		return m_gamePad.GetLeftStickX(deadZone);
	}
	float GetLeftStickY(SHORT deadZone = 8000) const {
		return m_gamePad.GetLeftStickY(deadZone);
	}
	float GetRightStickX(SHORT deadZone = 8000) const {
		return m_gamePad.GetRightStickX(deadZone);
	}
	float GetRightStickY(SHORT deadZone = 8000) const {
		return m_gamePad.GetRightStickY(deadZone);
	}

	// ---- ゲームパッド関連(生データ) ----
	bool GetPadState(XINPUT_STATE& out) const {
		return m_gamePad.GetState(out);
	}
	bool GetPadPreviousState(XINPUT_STATE& out) const {
		return m_gamePad.GetPreviousState(out);
	}

private:
	Keyboard m_keyboard;
	GamePad m_gamePad;
};
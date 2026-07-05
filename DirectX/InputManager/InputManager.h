#pragma once
#include "Keyboard.h"

class InputManager
{
public:
	InputManager(HWND hWnd)
		: m_keyboard(hWnd) {
	}

	void Initialize() {
		m_keyboard.Initialize();
	}

	void Update() {
		m_keyboard.Update();
	}

	// ---- キーボード関連(そのままKeyboardに委譲する) ----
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


private:
	Keyboard m_keyboard;
};
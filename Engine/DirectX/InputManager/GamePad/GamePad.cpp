#include"GamePad.h"



void GamePad::Update() {
	// 前フレームの状態を保存(上書きされる前に退避)
	m_preState = m_state;

	// 現在のコントローラーの状態を取得する
	ZeroMemory(&m_state, sizeof(XINPUT_STATE));
	XInputGetState(m_playerIndex, &m_state);
}

// ---- 生データがそのまま ----
bool GamePad::GetState(XINPUT_STATE& out) const {
	out = m_state;
	return true;
}

bool GamePad::GetPreviousState(XINPUT_STATE& out) const
{
	out = m_preState;
	return true;
}

// ---- 普段使いの便利関数 ----
bool GamePad::IsButtonDown(WORD button) const {
	return (m_state.Gamepad.wButtons & button) != 0;
}

bool GamePad::IsButtonTrigger(WORD button) const {
	bool now = (m_state.Gamepad.wButtons & button) != 0;   // 今フレーム押してる?
	bool prev = (m_preState.Gamepad.wButtons & button) != 0;   // 前フレーム押してる?

	return now && !prev;   // 今は押してる、かつ前は押してなかった
}

bool GamePad::IsButtonRelease(WORD button) const {
	bool now = (m_state.Gamepad.wButtons & button) != 0;
	bool prev = (m_preState.Gamepad.wButtons & button) != 0;

	return !now && prev;   // 今は押してない、かつ前は押してた
}

// ---- トリガー(LT/RT)の便利関数 ----
bool GamePad::IsLeftTriggerDown(BYTE threshold) const {
	return m_state.Gamepad.bLeftTrigger > threshold;
}

bool GamePad::IsRightTriggerDown(BYTE threshold ) const {
	return m_state.Gamepad.bRightTrigger > threshold;
}

BYTE GamePad::GetLeftTriggerValue() const {
	return m_state.Gamepad.bLeftTrigger;
}

BYTE GamePad::GetRightTriggerValue() const {
	return m_state.Gamepad.bRightTrigger;
}

// ---- 左スティック(正規化済み: -1.0〜1.0) ----
float GamePad::GetLeftStickX(SHORT deadZone) const {
	SHORT value = m_state.Gamepad.sThumbLX;
	if (value > -deadZone && value < deadZone) {//-deadzone~deadzoneの中なら反応しない
		return 0.0f;
	}
	return static_cast<float>(value) / 32767.0f;
}

float GamePad::GetLeftStickY(SHORT deadZone) const {
	SHORT value = m_state.Gamepad.sThumbLY;
	if (value > -deadZone && value < deadZone) {
		return 0.0f;
	}
	return static_cast<float>(value) / 32767.0f;
}

// ---- 右スティック(正規化済み: -1.0〜1.0) ----
float GamePad::GetRightStickX(SHORT deadZone) const {
	SHORT value = m_state.Gamepad.sThumbRX;
	if (value > -deadZone && value < deadZone) {
		return 0.0f;
	}
	return static_cast<float>(value) / 32767.0f;
}

float GamePad::GetRightStickY(SHORT deadZone) const {
	SHORT value = m_state.Gamepad.sThumbRY;
	if (value > -deadZone && value < deadZone) {
		return 0.0f;
	}
	return static_cast<float>(value) / 32767.0f;
}
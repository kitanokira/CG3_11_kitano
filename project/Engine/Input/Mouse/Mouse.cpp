#include"Mouse.h"
#include<cassert>

void Mouse::Initialize(IDirectInput8* directInput, HWND hWnd) {
	// マウスデバイスの生成
	HRESULT result = directInput->CreateDevice(GUID_SysMouse, &m_mouseDevice, NULL);
	assert(SUCCEEDED(result));

	// 入力データ形式のセット(マウス用。拡張ボタンにも対応したc_dfDIMouse2を使う)
	result = m_mouseDevice->SetDataFormat(&c_dfDIMouse2);
	assert(SUCCEEDED(result));

	// 排他制御レベルのセット
	result = m_mouseDevice->SetCooperativeLevel(
		hWnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	assert(SUCCEEDED(result));
}

void Mouse::Update() {
	// 前フレームの状態を保存
	m_preMouseState = m_mouseState;

	// マウス情報の取得開始
	m_mouseDevice->Acquire();

	// マウスの状態を取得する
	m_mouseDevice->GetDeviceState(sizeof(DIMOUSESTATE2), &m_mouseState);
}

bool Mouse::IsPressMouse(int32_t mouseNumber) const {
	return (m_mouseState.rgbButtons[mouseNumber] & 0x80) != 0;
}

bool Mouse::IsTriggerMouse(int32_t buttonNumber) const {
	bool now = (m_mouseState.rgbButtons[buttonNumber] & 0x80) != 0;   // 今フレーム押してる?
	bool prev = (m_preMouseState.rgbButtons[buttonNumber] & 0x80) != 0;   // 前フレーム押してる?

	return now && !prev;   // 今は押してる、かつ前は押してなかった
}

MouseMove Mouse::GetMouseMove() const {
	MouseMove move;
	move.x = m_mouseState.lX;
	move.y = m_mouseState.lY;
	move.z = m_mouseState.lZ;
	return move;
}

int32_t Mouse::GetWheel() const {
	return static_cast<int32_t>(m_mouseState.lZ);
}
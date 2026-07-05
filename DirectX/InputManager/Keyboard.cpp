#include"keyboard.h"
#include<cassert>

void Keyboard::Initialize() {

	//DirectInputの初期化
	HRESULT result = DirectInput8Create(
		GetModuleHandle(nullptr),
		DIRECTINPUT_VERSION,
		IID_IDirectInput8,
		(void**)&m_directInput,
		nullptr);
	assert(SUCCEEDED(result));

	// キーボードデバイスの生成
	result = m_directInput->CreateDevice(GUID_SysKeyboard, &m_keyboardDevice, NULL);
	assert(SUCCEEDED(result));
	// 入力データ形式のセット
	result = m_keyboardDevice->SetDataFormat(&c_dfDIKeyboard);   // 標準形式
	assert(SUCCEEDED(result));
	// 排他制御レベルのセット
	result = m_keyboardDevice->SetCooperativeLevel(
		m_hWnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY);
	assert(SUCCEEDED(result));
}


void Keyboard::Update() {

	// 前フレームの状態を保存(上書きされる前に退避)
	memcpy(m_preKey, m_key, sizeof(m_key));

	//キーボード情報の取得開始
	m_keyboardDevice->Acquire();

	// 全キーの入力状態を取得する
	m_keyboardDevice->GetDeviceState(sizeof(m_key), m_key);
}

bool Keyboard::IsKeyDown(BYTE keyNumber) const {
	return (m_key[keyNumber] & 0x80) != 0;
}

bool Keyboard::IsKeyUp(BYTE keyNumber) const {
	return (m_key[keyNumber] & 0x80) == 0;
}

bool Keyboard::IsKeyTrigger(BYTE keyNumber) const {
	bool now = (m_key[keyNumber] & 0x80) != 0;   // 今フレーム押してる?
	bool prev = (m_preKey[keyNumber] & 0x80) != 0;   // 前フレーム押してる?

	return now && !prev;   // 今は押してる、かつ前は押してなかった
}

bool Keyboard::IsKeyRelease(BYTE keyNumber) const {
	bool now = (m_key[keyNumber] & 0x80) != 0;
	bool prev = (m_preKey[keyNumber] & 0x80) != 0;

	return !now && prev;// 今は押してない、かつ前は押してた
}

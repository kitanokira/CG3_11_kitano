#include "InputManager.h"
#include "../../Window/WinApp.h"
#include <cassert>

// ---- staticメンバ変数の実体(プログラム中に1つだけ存在する) ----
ComPtr<IDirectInput8> Input::s_directInput;
std::unique_ptr<Keyboard> Input::s_keyboard;
std::unique_ptr<Mouse> Input::s_mouse;
std::unique_ptr<GamePad> Input::s_gamePad;


void Input::Initialize(WinApp* winApp) {
	assert(winApp != nullptr);

	// WinAppからウィンドウの情報を取り出す
	HINSTANCE hInstance = winApp->GetHInstance();
	HWND hWnd = winApp->GetHwnd();

	// 1. DirectInput全体のオブジェクトを、ここで1回だけ作る
	[[maybe_unused]] HRESULT result = DirectInput8Create(
		hInstance,
		DIRECTINPUT_VERSION,
		IID_IDirectInput8,
		(void**)s_directInput.GetAddressOf(),
		nullptr);
	assert(SUCCEEDED(result));

	// 2. できあがった s_directInput を使って、それぞれのデバイスを作る
	s_keyboard = std::make_unique<Keyboard>();
	s_mouse = std::make_unique<Mouse>();
	s_gamePad = std::make_unique<GamePad>(0);

	// 3. それぞれ初期化する
	s_keyboard->Initialize(s_directInput.Get(), hWnd);
	s_mouse->Initialize(s_directInput.Get(), hWnd);
	s_gamePad->Initialize();
}

void Input::Update() {
	s_keyboard->Update();
	s_mouse->Update();
	s_gamePad->Update();
}

bool Input::IsKeyDown(BYTE keyNumber) {
	return s_keyboard->IsKeyDown(keyNumber);
}

bool Input::IsKeyUp(BYTE keyNumber) {
	return s_keyboard->IsKeyUp(keyNumber);
}
bool Input::IsKeyTrigger(BYTE keyNumber) {
	return s_keyboard->IsKeyTrigger(keyNumber);
}
bool Input::IsKeyRelease(BYTE keyNumber) {
	return s_keyboard->IsKeyRelease(keyNumber);
}

// ---- ゲームパッド関連(ボタン) ----
bool Input::IsPadButtonDown(WORD button) {
	return s_gamePad->IsButtonDown(button);
}
bool Input::IsPadButtonTrigger(WORD button) {
	return s_gamePad->IsButtonTrigger(button);
}
bool Input::IsPadButtonRelease(WORD button) {
	return s_gamePad->IsButtonRelease(button);
}

// ---- ゲームパッド関連(トリガー) ----
bool Input::IsLeftTriggerDown(uint8_t threshold) {
	return s_gamePad->IsLeftTriggerDown(static_cast<BYTE>(threshold));
}
bool Input::IsRightTriggerDown(uint8_t threshold) {
	return s_gamePad->IsRightTriggerDown(static_cast<BYTE>(threshold));
}
BYTE Input::GetLeftTriggerValue() {
	return s_gamePad->GetLeftTriggerValue();
}
BYTE Input::GetRightTriggerValue() {
	return s_gamePad->GetRightTriggerValue();
}

// ---- ゲームパッド関連(スティック) ----
float Input::GetLeftStickX(uint16_t deadZone) {
	return s_gamePad->GetLeftStickX(static_cast<SHORT>(deadZone));
}
float Input::GetLeftStickY(uint16_t deadZone) {
	return s_gamePad->GetLeftStickY(static_cast<SHORT>(deadZone));
}
float Input::GetRightStickX(uint16_t deadZone) {
	return s_gamePad->GetRightStickX(static_cast<SHORT>(deadZone));
}
float Input::GetRightStickY(uint16_t deadZone) {
	return s_gamePad->GetRightStickY(static_cast<SHORT>(deadZone));
}

// ---- ゲームパッド関連(生データ) ----
bool Input::GetPadState(XINPUT_STATE& out) {
	return s_gamePad->GetState(out);
}
bool Input::GetPadPreviousState(XINPUT_STATE& out) {
	return s_gamePad->GetPreviousState(out);
}

// ---- マウス関連 ----
bool Input::IsPressMouse(int32_t mouseNumber) {
	return s_mouse->IsPressMouse(mouseNumber);
}
bool Input::IsTriggerMouse(int32_t buttonNumber) {
	return s_mouse->IsTriggerMouse(buttonNumber);
}
MouseMove Input::GetMouseMove() {
	return s_mouse->GetMouseMove();
}
int32_t Input::GetWheel() {
	return s_mouse->GetWheel();
}
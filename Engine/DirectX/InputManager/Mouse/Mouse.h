#pragma once
#include"../IInputDevice.h"
#include"../../ComPtr.h"
#include <Windows.h>
#include <string>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

struct MouseMove
{
	long x;
	long y;
	long z;   // ホイールの回転量(必要なら使う、なくてもいい)
};

class Mouse : public IInputDevice
{
public:
	

	Mouse(ComPtr<IDirectInput8> directInput, HWND hWnd)
		: m_directInput(directInput)
		, m_hWnd(hWnd) {
	}

	void Initialize() override;
	void Update() override;
	void Release() override {
		if (m_mouseDevice) {
			m_mouseDevice->Unacquire();
		}
	}

	/// <summary>
	/// マウスの押下をチェック
	/// </summary>
	/// <param name="buttonNumber">マウスボタン番号(0:左,1:右,2:中,3~7:拡張マウスボタン)</param>
	/// <returns>押されているか</returns>
	bool IsPressMouse(int32_t mouseNumber) const;

	/// <summary>
	/// マウスのトリガーをチェック。押した瞬間だけtrueになる
	/// </summary>
	/// <param name="buttonNumber">マウスボタン番号(0:左,1:右,2:中,3~7:拡張マウスボタン)</param>
	/// <returns>トリガーか</returns>
	bool IsTriggerMouse(int32_t buttonNumber) const;

	/// <summary>
	/// マウス移動量を取得
	/// </summary>
	/// <returns>マウス移動量</returns>
	MouseMove GetMouseMove() const;

	/// <summary>
	/// ホイールスクロール量を取得する
	/// </summary>
	/// <returns>ホイールスクロール量。奥側に回したら+。Windowsの設定で逆にしてたら逆</returns>
	int32_t GetWheel() const;

private:
	ComPtr<IDirectInput8> m_directInput;
	HWND m_hWnd;
	ComPtr<IDirectInputDevice8> m_mouseDevice;

	DIMOUSESTATE2 m_mouseState = {};
	DIMOUSESTATE2 m_preMouseState = {};
};

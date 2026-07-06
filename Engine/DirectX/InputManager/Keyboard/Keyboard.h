#pragma once
#include"../IInputDevice.h"
#include"../../ComPtr.h"
#define DIRECTINPUT_VERSION 0x0800  //DirectInputのバージョン指定
#include <dinput.h>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")


class Keyboard : public IInputDevice
{
public:
	Keyboard(ComPtr<IDirectInput8> directInput,HWND hWnd)
		: m_directInput(directInput)
		,m_hWnd(hWnd) {
	}

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 毎フレーム更新
	/// </summary>
	void Update() override;

	void Release() override {
	}

	/// <summary>
	/// キーの押下をチェック(押されてる)
	/// </summary>
	/// <param name="keyNumber"></param>
	/// <returns>押されているか</returns>
	bool IsKeyDown(BYTE keyNumber) const;

	/// <summary>
	/// キーの押上をチェック(押されていない)
	/// </summary>
	/// <param name="keyNumber"></param>
	/// <returns>押されていないか</returns>
	bool IsKeyUp(BYTE keyNumber) const;

	/// <summary>
	/// キーのトリガーをチェック(押した瞬間)
	/// </summary>
	/// <param name="keyNumber"></param>
	/// <returns>押された瞬間か</returns>
	bool IsKeyTrigger(BYTE keyNumber) const;

	/// <summary>
	/// キーのリリースをチェック(離した瞬間)
	/// </summary>
	/// <param name="keyNumber"></param>
	/// <returns></returns>
	bool IsKeyRelease(BYTE keyNumber) const;

private:
	HWND m_hWnd;
	ComPtr<IDirectInput8> m_directInput;
	ComPtr<IDirectInputDevice8> m_keyboardDevice;

	BYTE m_key[256] = {};//現在のキー状態
	BYTE m_preKey[256] = {};//前のキー状態
};
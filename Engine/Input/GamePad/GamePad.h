#pragma once
#include "Input/IInputDevice.h"
#include <Windows.h>
#include <Xinput.h>
#pragma comment(lib, "xinput.lib")


class GamePad : public IInputDevice
{
public:

	GamePad(int playerIndex)
		: m_playerIndex(playerIndex) {
	}

	void Initialize(){
	}

	void Update() override;

	void Release() override {
	}

	// ---- 生データがそのまま欲しい人向け ----

	
	/*　こんな感じに使える　まだない操作、特殊な操作をしたい人向け
	XINPUT_STATE state;
	gamePad.GetState(state);

	if (state.Gamepad.sThumbLX > 10000) {
		// 自分で右スティックの判定をする
	}
	*/

	/// <summary>
	/// 現フレームの情報
	/// </summary>
	/// <param name="out"></param>
	/// <returns></returns>
	bool GetState(XINPUT_STATE& out) const;

	/// <summary>
	/// 前フレームの情報
	/// </summary>
	/// <param name="out"></param>
	/// <returns></returns>
	bool GetPreviousState(XINPUT_STATE& out) const;


	// ---- 普段使いの便利関数(今まで作ってきたもの) ----

	/// <summary>
	/// ボタンの押下をチェック(押されてる)
	/// </summary>
	/// <param name="keyNumber"></param>
	/// <returns>押されているか</returns>
	bool IsButtonDown(WORD button) const;

	/// <summary>
	/// ボタンが押された瞬間か
	/// </summary>
	/// <param name="button"></param>
	/// <returns>押されたか</returns>
	bool IsButtonTrigger(WORD button) const;

	/// <summary>
	/// ボタンが離された状態か
	/// </summary>
	/// <param name="button"></param>
	/// <returns>離したか</returns>
	bool IsButtonRelease(WORD button) const;


	// ---- トリガー(LT/RT)の便利関数 ----

	/// <summary>
	/// 一定以上押し込んだらtrue LTボタン
	/// </summary>
	/// <param name="threshold"></param>
	/// <returns></returns>
	bool IsLeftTriggerDown(BYTE threshold = 30) const;

	/// <summary>
	/// 一定以上押し込んだらtrue RTボタン
	/// </summary>
	/// <param name="threshold"></param>
	/// <returns></returns>
	bool IsRightTriggerDown(BYTE threshold = 30) const;

	/// <summary>
	/// 押し込み具合　LTボタン
	/// </summary>
	/// <returns></returns>
	BYTE GetLeftTriggerValue() const;


	/// <summary>
	/// 押し込み具合　RTボタン
	/// </summary>
	/// <returns></returns>
	BYTE GetRightTriggerValue() const;

	// ---- 左スティック(正規化済み: -1.0〜1.0) ----
	float GetLeftStickX(SHORT deadZone = 8000) const;

	float GetLeftStickY(SHORT deadZone = 8000) const;

	// ---- 右スティック(正規化済み: -1.0〜1.0) ----
	float GetRightStickX(SHORT deadZone = 8000) const;

	float GetRightStickY(SHORT deadZone = 8000) const;

private:
	int m_playerIndex;   // 何番目のコントローラーか(0〜3)
	XINPUT_STATE m_state = {};
	XINPUT_STATE m_preState = {};
};

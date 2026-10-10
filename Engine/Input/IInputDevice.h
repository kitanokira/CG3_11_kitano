#pragma once

// -----------------------------------------------------
// 入力デバイスの共通インターフェース
//
// キーボード(DirectInput)、将来追加するゲームパッド(XInput)など、
// すべての入力デバイスはこのインターフェースを実装する。
// InputManager はこのインターフェース越しに各デバイスを扱うため、
// デバイスの種類が増えても呼び出し側のコードを変えずに済む。
// -----------------------------------------------------
class IInputDevice
{
public:
	virtual ~IInputDevice() = default;

	// デバイスの初期化(生成に失敗したらfalse)
	//virtual void Initialize() = 0;

	// 毎フレーム呼び出して入力状態を更新する
	virtual void Update() = 0;

	// 終了処理
	virtual void Release() = 0;
};

#pragma once
#include <Engine.h>
#include <memory>
#include <vector>

/// <summary>
/// 数字を画像(numbers.png: 0~9を横に並べた1枚)で表示する
/// ImGui は Release で消えるので、ゲーム画面の数字はこれで描く
/// </summary>
class NumberDisplay {
public:
	// 表示位置(position)を、数字のどこに合わせるか
	enum class Align {
		kLeft,   // position が、数字の左端
		kCenter, // position が、数字の中央
		kRight,  // position が、数字の右端(桁が増えても、右端が動かない。スコア向き)
	};

	/// <summary>
	/// 準備する。maxDigits は、表示できる最大の桁数(Sprite をその数だけ作る)
	/// </summary>
	void Initialize(uint32_t textureHandle, int maxDigits);

	/// <summary>
	/// 表示する数を決める(0 ~ 最大値の範囲に収める。マイナスは表示できない)
	/// </summary>
	void SetValue(int value);

	void SetPosition(const Vector2& position) { position_ = position; }
	void SetDigitSize(float size) { digitSize_ = size; }   // 1桁の高さ(ピクセル)
	void SetScale(float scale) { scale_ = scale; }         // 拡大率(カウントダウンの演出用)
	void SetRotation(float radians) { rotation_ = radians; } // 数字全体の回転(ラジアン。残り時間の揺れの演出用)
	void SetAlign(Align align) { align_ = align; }
	void SetColor(const Vector4& color);                   // 白い画像に、色を掛ける

	/// <summary>
	/// いま表示している数字全体の幅(ピクセル)。「＋」を数字の横に置くときなどに使う
	/// </summary>
	float GetTotalWidth() const;

	/// <summary>
	/// 描画の登録をする(毎フレーム呼ぶ。実際に描かれるのは EndFrame)
	/// </summary>
	void Draw();

private:
	// numbers.png の、1マスの大きさ(ピクセル)。画像と合わせること
	static constexpr float kCellWidth = 128.0f;
	static constexpr float kCellHeight = 128.0f;

	// 1桁につき、Sprite を1つ持つ
	std::vector<std::unique_ptr<Sprite>> sprites_;

	int value_ = 0;
	int maxValue_ = 0;            // 表示できる最大の数(2桁なら99)
	Vector2 position_ = { 0.0f, 0.0f };
	float digitSize_ = 64.0f;
	float scale_ = 1.0f;
	float rotation_ = 0.0f;       // 数字全体の回転(ラジアン)。0 なら回転しない
	Align align_ = Align::kLeft;
};

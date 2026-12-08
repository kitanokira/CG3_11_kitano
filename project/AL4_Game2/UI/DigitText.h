#pragma once
#include <Engine.h>
#include <memory>
#include <string>
#include <vector>

// 数字の画像(counter_digits.png)から1文字ずつ切り出して、横に並べて出す。
// - 使える文字は '0'〜'9' と '/'(画像のマスの並び順と同じ)
// - 目標数(「3/10」)と、連鎖数(「3」)の両方で使う。並べ方の計算を1か所にまとめるためのクラス
// - 使い方: Initialize で1回作る → 文字が変わったら SetText → 置く場所が変わったら Layout → 毎フレーム Draw
class DigitText {
public:
	/// <summary>
	/// 最初に1回だけ: 文字のスプライトを、最大の文字数ぶん作っておく
	/// </summary>
	/// <param name="texture">数字の画像</param>
	/// <param name="maxChars">いちばん多いときの文字数(例: 「10/10」なら 5)</param>
	void Initialize(uint32_t texture, int maxChars);

	// 出す文字を決める
	// - maxChars より長い分は、出さない
	void SetText(const std::string& text);

	// 並べたときの横幅(ピクセル)
	// - 幅 = 文字数 × 1文字ぶん進む量 × 倍率
	// - 例: 「3/10」(4文字)、進む量 24、倍率 1 → 96
	float GetWidth(float scale = 1.0f) const;

	/// <summary>
	/// 画面での位置と大きさを決める
	/// </summary>
	/// <param name="leftCenter">並びの左端の、縦の真ん中の位置</param>
	/// <param name="scale">ふだんの大きさに掛ける倍率(1 = ふだんの大きさ。弾ませるときに使う)</param>
	void Layout(const Vector2& leftCenter, float scale = 1.0f);

	// 全部の文字の色を変える(画像の色に掛け算される。白 = 画像のまま)
	void SetColor(const Vector4& color);

	// 毎フレーム: 描く注文を出す
	void Draw();

private:
	std::vector<std::unique_ptr<Sprite>> chars_;   // 1文字 = 1枚
	int charCount_ = 0;                            // 今使っている文字の数(先頭からこの数だけ描く)
	float cellHeight_ = 0.0f;                      // 数字の画像の1マスの高さ(元の画像のピクセル)
};

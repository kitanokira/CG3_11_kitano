#pragma once
#include <Engine.h>
#include <memory>

// 枠と中身の2枚でできたゲージ。
// - 割合(0 ～ 1)を渡すと、中身が右から欠けていく
// - 画像は2倍サイズで作ってあるので、UiConfig::kScale を掛けて表示する
// - 中身の画像は白。色は color で付ける
class Gauge {
public:
	/// <summary>
	/// 最初に1回だけ: 枠と中身のスプライトを作り、並べる
	/// </summary>
	/// <param name="frameTexture">枠の画像</param>
	/// <param name="fillTexture">中身の画像(白)</param>
	/// <param name="position">枠の左上(1280x720 の画面の座標)</param>
	/// <param name="color">中身の色</param>
	void Initialize(uint32_t frameTexture, uint32_t fillTexture, const Vector2& position, const Vector4& color);

	// 中身の量を決める(0 = 空、1 = 満タン。範囲の外は、0 か 1 にそろえる)
	void SetRatio(float ratio);

	// 中身の色を変える(HP が少ないと赤くする、などに使う)
	void SetColor(const Vector4& color);

	// 描く注文を出す。毎フレーム呼ぶ(呼ばなかったフレームは、表示されない)
	void Draw();

private:
	std::unique_ptr<Sprite> frame_;   // 枠(中の暗い部分も含む)
	std::unique_ptr<Sprite> fill_;    // 中身

	Vector2 fillScreenSize_ = {};    // 満タンのときの、中身の表示サイズ(画面のピクセル)
	Vector2 fillTextureSize_ = {};   // 中身の画像の、元のサイズ(2倍サイズのピクセル)
};

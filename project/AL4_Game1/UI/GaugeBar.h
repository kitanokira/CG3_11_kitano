#pragma once
#include <Engine.h>
#include <memory>

/// <summary>
/// 横長のゲージ(枠の上に、中身を重ねて、割合に応じて中身を伸ばす)
/// 中身の画像は白い絵にしておき、色は SetFillColor で付ける
/// </summary>
class GaugeBar {
public:
	/// <param name="frameTexture">枠の画像</param>
	/// <param name="fillTexture">中身の画像(白)</param>
	/// <param name="position">枠の左上の位置(画面の座標)</param>
	/// <param name="frameSize">枠を画面に出す大きさ</param>
	/// <param name="fillOffset">枠の左上から、中身の左上までのずれ</param>
	/// <param name="fillSize">中身を、満タンのときに画面に出す大きさ</param>
	void Initialize(uint32_t frameTexture, uint32_t fillTexture, const Vector2& position,
		const Vector2& frameSize, const Vector2& fillOffset, const Vector2& fillSize);

	void SetRatio(float ratio);                    // 満タンに対する割合(0.0 ~ 1.0)
	void SetFillColor(const Vector4& color);       // 中身の色

	/// <summary>
	/// 描画の登録をする(毎フレーム呼ぶ。枠 → 中身の順に重なる)
	/// </summary>
	void Draw();

private:
	// 中身の画像の大きさ(ピクセル)。gauge_fill.png と合わせること
	static constexpr float kFillTexWidth = 616.0f;
	static constexpr float kFillTexHeight = 48.0f;

	std::unique_ptr<Sprite> frame_;
	std::unique_ptr<Sprite> fill_;
	Vector2 fillSize_ = { 0.0f, 0.0f };
	float ratio_ = 0.0f;
};

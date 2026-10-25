#pragma once
#include <Engine.h>
#include <memory>

/// <summary>
/// 文字などの画像を1枚出す(中心を基準に置く。拡大縮小と色の変更ができる)
/// </summary>
class UIImage {
public:
	/// <summary>
	/// size は、拡大率 1.0 のときに画面に出す大きさ(ピクセル)
	/// </summary>
	void Initialize(uint32_t textureHandle, const Vector2& size);

	void SetPosition(const Vector2& position) { position_ = position; }   // 画像の中心の位置
	void SetScale(float scale) { scale_ = scale; }
	void SetColor(const Vector4& color);                                   // 色(暗くしたり、透明にしたりする)

	/// <summary>
	/// 描画の登録をする(毎フレーム呼ぶ。実際に描かれるのは EndFrame)
	/// </summary>
	void Draw();

private:
	std::unique_ptr<Sprite> sprite_;
	Vector2 baseSize_ = { 0.0f, 0.0f };
	Vector2 position_ = { 0.0f, 0.0f };
	float scale_ = 1.0f;
};

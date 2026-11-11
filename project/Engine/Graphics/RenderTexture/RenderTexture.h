#pragma once
#include <d3d12.h>
#include <stdint.h>
#include "Base/ComPtr.h"
#include "Math/Vector.h"

/// <summary>
/// 描き先にできる画像(RenderTexture)。描いたあとは、普通のテクスチャとして、Sprite などに貼れる
/// 使い方:
///   Initialize(w, h) を、シーンのInitializeで1回だけ呼ぶ
///   シーンのDrawで、Begin() と End() の間に、その場で描く物(Skysphere、Water、Engine::DrawSphere など)を呼ぶ
///   GetTextureHandle() を、Sprite::Create や Engine::DrawSphere などに渡す
/// </summary>
class RenderTexture {
public:
	RenderTexture() = default;
	~RenderTexture();   // 表への登録を外し、SRVを返す(画像と深度バッファは、ComPtrが自動で解放する)

	// コピー禁止(画像とSRVの持ち主が、2人になってしまうため)
	RenderTexture(const RenderTexture&) = delete;
	RenderTexture& operator=(const RenderTexture&) = delete;

	/// <summary>
	/// 画像・深度バッファ・ビュー・SRVを作る(1回だけ)
	/// </summary>
	/// <param name="width">画像の幅(ピクセル)</param>
	/// <param name="height">画像の高さ(ピクセル)</param>
	/// <param name="clearColor">Begin のたびに、この色で塗りつぶす</param>
	void Initialize(uint32_t width, uint32_t height, const Vector4& clearColor = { 0.0f, 0.0f, 0.0f, 1.0f });

	/// <summary>
	/// ここから、描き先がこの画像になる(画像と深度を、クリアする)
	/// </summary>
	void Begin();

	/// <summary>
	/// 描き先を、画面に戻す(この画像は、テクスチャとして読める状態になる)
	/// </summary>
	void End();

	/// <summary>普通のテクスチャとして使えるハンドル(Sprite::Create や Engine::DrawSphere などに渡せる)</summary>
	uint32_t GetTextureHandle() const {
		return textureHandle_;
	}
	uint32_t GetWidth() const {
		return width_;
	}
	uint32_t GetHeight() const {
		return height_;
	}
	/// <summary>縦横比(Camera::SetAspectRatio に渡す)</summary>
	float GetAspectRatio() const {
		return static_cast<float>(width_) / static_cast<float>(height_);
	}

private:
	ComPtr<ID3D12Resource> colorResource_;        // 色の画像(本体)
	ComPtr<ID3D12Resource> depthResource_;        // 深度バッファ(本体)
	ComPtr<ID3D12DescriptorHeap> rtvHeap_;        // RTV用の、自分専用の小さなヒープ(1枠)
	ComPtr<ID3D12DescriptorHeap> dsvHeap_;        // DSV用の、自分専用の小さなヒープ(1枠)
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_{};     // RTVの場所(ヒープの先頭)
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_{};     // DSVの場所(ヒープの先頭)

	D3D12_VIEWPORT viewport_{};                   // この画像の大きさのビューポート(Initializeで作る)
	D3D12_RECT scissorRect_{};                    // 同じく、シザリング矩形

	uint32_t srvIndex_ = 0;                       // SrvManagerからもらった枠の番号
	uint32_t textureHandle_ = 0;                  // TextureManagerの表の、行番号

	uint32_t width_ = 0;
	uint32_t height_ = 0;
	Vector4 clearColor_ = { 0.0f, 0.0f, 0.0f, 1.0f };

	bool isInitialized_ = false;                  // Initialize済みか(2回呼んだ時と、デストラクタの判断に使う)
	bool isBegun_ = false;                        // Begin と End の対応を、assertで見張る
};

#pragma once
#include <d3d12.h>
#include <stdint.h>
#include "Base/ComPtr.h"
#include "Render/Renderable.h"

class Camera;

/// <summary>
/// 空(天球)。カメラを囲む球に、空の画像を貼って描く
/// 専用のパイプライン(PipelineKind::Sky)で描くので、常に一番奥に描かれ、カメラの移動にもついてくる
/// Renderable(フェーズ: Background)。作ると RenderSystem が、視点ごとに自動で描く(シーンは Draw を呼ばなくてよい)
/// </summary>
class Skysphere : public Renderable {
public:
	/// <summary>頂点バッファとインデックスバッファを作る</summary>
	Skysphere();
	~Skysphere() = default;

	/// <summary>空の画像を設定する(Engine::LoadTexture が返したハンドル)</summary>
	void SetTexture(uint32_t textureHandle) {
		textureHandle_ = textureHandle;
		hasTexture_ = true;
	}

	/// <summary>
	/// 描く(その場で描画コマンドを積む。RenderSystem が呼ぶ。RenderTexture に手で描く時は、直接呼んでもよい)
	/// 画像が未設定のあいだは、何もしない(ChangeScene で作られてから Initialize までの間に、呼ばれても安全)
	/// </summary>
	void Draw(const Camera& camera) override;

private:
	void CreateVertexBuffer();
	void CreateIndexBuffer();

	// 球の分割数(経度・緯度)
	static constexpr uint32_t kSubdivision = 32;
	static constexpr uint32_t kVertexCount = (kSubdivision + 1) * (kSubdivision + 1);
	static constexpr uint32_t kIndexCount = kSubdivision * kSubdivision * 6;

	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	ComPtr<ID3D12Resource> indexResource_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	uint32_t textureHandle_ = 0;   // 空の画像(TextureManagerのハンドル)
	bool hasTexture_ = false;      // 画像が設定されたか(設定されるまでは、描かない)
};

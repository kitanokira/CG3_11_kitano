#pragma once
#include <stdint.h>
#include "Camera/Camera.h"
#include "Graphics/RenderTexture/RenderTexture.h"
#include "Math/Transform.h"

/// <summary>
/// 平面反射(水面・鏡)用の部品。反射カメラと、その絵を描く画像(RenderTexture)を持つ
/// 反射カメラは、画面のカメラを、平面で折り返した位置・向きに置いた、普通のカメラ
/// RenderSystem が、毎フレーム、画面のカメラに合わせて動かし、ほかの視点より先に、画像へ描く
/// </summary>
/// <remarks>
/// 使い方: Initialize を1回呼ぶ → 毎フレーム SetPlane で平面を渡す → 画像は GetTextureHandle で読む
/// 反射カメラは CameraManager には登録しない(画面のカメラが決まったあと、RenderSystem が動かすため)
/// </remarks>
class PlanarReflection {
public:
	PlanarReflection() = default;
	~PlanarReflection();   // RenderSystem の名簿から、自分を外す(Renderable と同じ)

	// コピー禁止(RenderSystem が、このアドレスを覚えているため)
	PlanarReflection(const PlanarReflection&) = delete;
	PlanarReflection& operator=(const PlanarReflection&) = delete;

	/// <summary>
	/// 反射の画像とカメラを作り、RenderSystem の名簿に載せる(1回だけ。2回目以降は何もしない)
	/// 反射カメラは、水(Layer::Water)とデバッグ線(Layer::DebugLine)を描かない
	/// </summary>
	void Initialize(uint32_t width, uint32_t height);

	/// <summary>
	/// 反射する平面(平面上の1点と、表の向き)。毎フレーム呼んでよい。法線は、長さ1に直して保存する
	/// </summary>
	void SetPlane(const Vector3& point, const Vector3& normal);

	/// <summary>
	/// 今フレーム、このカメラ用の反射の画像を作ったか(水を描く直前に聞く)
	/// 作らなかったフレーム(水中・無効)は sourceCamera_ が nullptr なので、必ず false
	/// </summary>
	bool IsReadyFor(const Camera& camera) const {
		return sourceCamera_ == &camera;
	}

	/// <summary>反射の画像(普通のテクスチャとして使えるハンドル)</summary>
	uint32_t GetTextureHandle() const {
		return renderTexture_.GetTextureHandle();
	}
	/// <summary>反射カメラの View × Projection(水のシェーダーが、画像の読む位置を求めるのに使う)</summary>
	const Matrix4x4& GetViewProjectionMatrix() const {
		return camera_.GetViewProjectionMatrix();
	}
	/// <summary>反射カメラ(cullingMask の調整などに使う)</summary>
	Camera& GetCamera() {
		return camera_;
	}

	/// <summary>反射を作るかどうかのスイッチ。false の間は、反射の絵を描く負荷が、丸ごと消える</summary>
	bool isEnabled = true;

private:
	friend class RenderSystem;   // 次の2つは、RenderSystem だけが呼ぶ

	/// <summary>
	/// 画面のカメラから、反射カメラを計算して、GPUへ送る(RenderSystem が、毎フレーム、必ず呼ぶ)
	/// 作らない場合(未初期化 / isEnabled が false / source が nullptr / 画面のカメラが平面の裏側)は false を返す
	/// </summary>
	bool UpdateCamera(const Camera* source);

	RenderTexture& GetRenderTexture() {
		return renderTexture_;
	}

	RenderTexture renderTexture_;   // カメラより先に宣言する(壊れる順は、宣言の逆)
	Camera camera_;                 // 反射カメラ
	Vector3 planePoint_ = { 0.0f, 0.0f, 0.0f };
	Vector3 planeNormal_ = { 0.0f, 1.0f, 0.0f };
	float clipPlaneOffset_ = 0.05f;          // 近クリップ面を、平面より少し(この距離)奥へ下げる。ぴったりだと、水際に隙間ができるため
	const Camera* sourceCamera_ = nullptr;   // 今フレーム、どのカメラ用に作ったか(作らなかったら nullptr)
	bool isInitialized_ = false;
};

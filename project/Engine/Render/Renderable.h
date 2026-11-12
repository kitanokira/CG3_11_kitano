#pragma once
#include "Layer.h"

class Camera;

/// <summary>
/// 描く順番(視点の中で、上から順に描かれる)。必要になったら、足していく
/// </summary>
enum class RenderPhase {
	Background,   // 背景(空)
	Opaque,       // 不透明(水など。Object3D は、ModelBatcher が、この次に描く)
};

/// <summary>
/// RenderSystem が、視点(カメラ)ごとに、自動で描く物の共通の窓口
/// 作ると、RenderSystem の一覧に登録され、壊れると、外れる(Object3D と同じ考え方)
/// 使い方: これを継承して、Draw(camera) を実装する。シーンは、Draw を呼ばなくてよい
/// </summary>
/// <remarks>
/// 登録するのは this のアドレスなので、コピーもムーブもできない(シーンのメンバとして、値で持つ)
/// 同じフェーズの中では、作った(登録した)順に描かれる
/// 注意: シーンのオブジェクトは、ChangeScene で作られた時点で登録される(Initialize は、次のフレーム)
///       そのため、Draw は、Initialize 前に呼ばれても、安全であること(未設定なら、何もしない)
/// </remarks>
class Renderable {
public:
	explicit Renderable(RenderPhase phase);
	virtual ~Renderable();

	Renderable(const Renderable&) = delete;
	Renderable& operator=(const Renderable&) = delete;

	/// <summary>指定のカメラから見た絵を描く(RenderSystem が呼ぶ。描き先は、呼ぶ前に設定済み)</summary>
	virtual void Draw(const Camera& camera) = 0;

	RenderPhase GetPhase() const {
		return phase_;
	}

	// falseの間は、描かない(Object3D の isVisible と同じ。どのカメラからも描かない)
	bool isVisible = true;

	// この物のレイヤー。カメラの cullingMask に、このレイヤーが入っていないと、そのカメラからは描かれない
	uint32_t layer = Layer::Default;

private:
	RenderPhase phase_;
};

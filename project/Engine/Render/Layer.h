#pragma once
#include <cstdint>

/// <summary>
/// レイヤー(物とカメラの、「描く / 描かない」を決める印)。番号は 0〜31(最大32個)
/// 物は、自分の番号を持つ(Renderable::layer)。カメラは、描いてよい番号を、ビットで持つ(Camera::cullingMask)
/// 判定は RenderSystem が行う(カメラの cullingMask に、物の番号のビットが立っていれば、描く)
/// </summary>
namespace Layer {
	constexpr uint32_t Default   = 0;   // 普通の物
	constexpr uint32_t Water     = 1;   // 水(反射カメラは、描かない)
	constexpr uint32_t DebugLine = 2;   // デバッグ線
}

/// <summary>レイヤーの番号を、ビットに直す(番号 N のビットだけが 1 の値)</summary>
constexpr uint32_t LayerBit(uint32_t layer) {
	return 1u << layer;
}

// 全部のレイヤー(Camera::cullingMask の既定)
constexpr uint32_t kAllLayers = 0xFFFFFFFFu;

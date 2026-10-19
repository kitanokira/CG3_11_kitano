#pragma once
#include "Camera.h"


class DebugCamera {
public:
    /// <summary>
    /// 初期化(camera_の定数バッファを作る。CameraManagerに登録して使うなら、必須)
    /// </summary>
    void Initialize();

    /// <summary>
    /// 更新(入力を受けてcamera_を動かし、自分の定数バッファへ転送する)
    /// </summary>
    void Update();

    Camera& GetCamera() {
        return camera_;
    }

private:
    Camera camera_;

    // 累積回転行列(オイラー角の代わり)
    Matrix4x4 matRot_ = MakeIdentity4x4();
    // 注視点(ピボットポイント)
    Vector3 pivot_ = { 0, 0, 0 };
    // ピボットからカメラまでの距離
    float distance_ = 30.0f;
};
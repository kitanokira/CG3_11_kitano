#pragma once
#include "Camera.h"


class DebugCamera {
public:
    /// <summary>
    /// 更新(入力を受けてcamera_のtransformを操作する)
    /// </summary>
    void Update();

    Camera& GetCamera() {
        return camera_;
    }

private:
    Camera camera_;
};
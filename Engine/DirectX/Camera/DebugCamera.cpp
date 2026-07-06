#include "DebugCamera.h"

void DebugCamera::Update() {
    // 入力によるカメラの移動・回転
    // 例:
    // if (engine->IsKeyDown(DIK_W)) camera_.transform_.translate.z += moveSpeed;
    // camera_.transform_.rotate.y += mouseMoveX * sensitivity;

    // ビュー・射影行列の更新
    camera_.Update();
}
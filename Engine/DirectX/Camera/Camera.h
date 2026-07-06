#pragma once
#include"../../Math/Transform.h"
#include"../../WIndow/WindowConfig.h"

class Camera {
public:
    Camera() = default;

    /// <summary>
    /// 行列を更新する(毎フレーム呼ぶ)
    /// </summary>
    void Update();

    // ゲッター
    const Matrix4x4& GetViewMatrix() const {
        return viewMatrix_;
    }
    const Matrix4x4& GetProjectionMatrix() const {
        return projectionMatrix_;
    }
    Transform& GetTransform() {
        return transform_;
    }

    // ImGuiなどから直接いじれるように公開
    Transform transform_{ {1.0f,1.0f,1.0f}, {0.0f,0.0f,0.0f}, {0.0f,0.0f,-10.0f} };
    float fovY_ = 0.45f;
    // ビューポートのアスペクト比
    float aspectRatio_ = float(kClientWidth) / float(kClientHeight);
    // 深度限界（手前側）
    float nearZ_ = 0.1f;
    // 深度限界（奥側）
    float farZ_ = 100.0f;

private:
    Matrix4x4 viewMatrix_;
    Matrix4x4 projectionMatrix_;
};
#pragma once
#include <d3d12.h>
#include"Base/ComPtr.h"
#include"Math/Transform.h"
#include<memory>

class LightManager
{
public:
    static LightManager* GetInstance();
    static void Terminate();

    void Initialize();

    void SetDirectionalLight(
        const Vector4& color,
        const Vector3& direction,
        float intensity);

    // 環境マップ(空の画像)を設定する。textureHandle は Engine::LoadTexture の戻り値
    // -1 で解除する(解除すると、白い1x1の画像が渡される)
    void SetEnvironmentMap(int textureHandle) {
        environmentTextureHandle_ = textureHandle;
    }

    // 設定されている環境マップのハンドルを返す(未設定は -1)。水など、専用パイプラインで描く物が借りる
    int GetEnvironmentMap() const {
        return environmentTextureHandle_;
    }

    // ライトと環境マップを、コマンドリストに渡す(Object3D用のパイプラインを設定した後に呼ぶ)
    void Bind(ID3D12GraphicsCommandList* commandList);

private:

    LightManager(const LightManager&) = delete;
    LightManager& operator=(const LightManager&) = delete;

    static std::unique_ptr<LightManager> sInstance_;

public:
    // make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class LightManager;
    };
    explicit LightManager(ConstructorKey) {}

private:
    ~LightManager() = default;
    friend std::default_delete<LightManager>;

    DirectionalLight directionalLight_ = {};

    ComPtr<ID3D12Resource> directionalLightResource_;

    DirectionalLight* directionalLightData_ = {};

    int environmentTextureHandle_ = -1;   // 環境マップ(TextureManagerのハンドル)。-1 = 未設定
};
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
};
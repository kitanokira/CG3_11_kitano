#pragma once
#include"Transform.h"
#include <d3d12.h>
#include <wrl.h>
#include <cassert>

// GPUに転送するデータ
struct ConstBufferDataWorldTransform {
    Matrix4x4 world;
    Matrix4x4 worldInverseTranspose;
};

class WorldTransform {
public:
    WorldTransform() = default;
    ~WorldTransform() = default;

    /// <summary>
    /// 定数バッファの生成・Mapを行う(最初に1回だけ呼ぶ)
    /// </summary>
    void Initialize();

    /// <summary>
    /// ワールド行列を計算し、定数バッファに転送する(毎フレーム呼ぶ)
    /// </summary>
    void TransferMatrix();

    /// <summary>
    /// 今のscale_/rotation_/translation_と親から、ワールド行列をその場で計算して返す
    /// matWorld_を読まず(1フレーム前の値にならない)、GPUへも書き込まない。親がいれば、親もその場で計算する
    /// 当たり判定などで、ワールド座標だけが欲しいときに使う
    /// </summary>
    Matrix4x4 CalcWorldMatrix() const;

    /// <summary>
    /// CBVのGPU仮想アドレスを取得(Draw時にbindするため)
    /// </summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const {
        return constBuffer_->GetGPUVirtualAddress();
    }

    /// <summary>
    /// GPUに転送済みのデータ(ワールド行列など)を読む
    /// まとめ描画で、複数のデータを1つのバッファに並べるときに使う
    /// Initialize後、TransferMatrixを呼んだあとの値が返る
    /// </summary>
    const ConstBufferDataWorldTransform& GetData() const {
        assert(constMap_);
        return *constMap_;
    }

    // トランスフォーム(ImGuiなどから直接いじれるように公開)
    // ローカルスケール
    Vector3 scale_ = { 1, 1, 1 };
    // X,Y,Z軸回りのローカル回転角
    Vector3 rotation_ = { 0, 0, 0 };
    // ローカル座標
    Vector3 translation_ = { 0, 0, 0 };

    // 親となるワールド変換へのポインタ(nullptrなら親なし)
    const WorldTransform* parent_ = nullptr;

    // ローカル→ワールド変換行列(他クラスから参照したい場合用に公開)
    Matrix4x4 matWorld_ = {};

private:
    // 定数バッファ本体(Upload Heap)
    Microsoft::WRL::ComPtr<ID3D12Resource> constBuffer_;
    // Map済みポインタ(ここに書き込むとGPUに反映される)
    ConstBufferDataWorldTransform* constMap_ = nullptr;

    void CreateConstBuffer();
    void Map();

    // コピー禁止(1インスタンス1バッファなので複製を許すとバグの元)
    WorldTransform(const WorldTransform&) = delete;
    WorldTransform& operator=(const WorldTransform&) = delete;
};
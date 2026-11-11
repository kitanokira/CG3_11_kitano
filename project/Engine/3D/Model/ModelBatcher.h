#pragma once
#include "ObjModel.h"
#include "Math/WorldTransform.h"
#include "Math/Material.h"
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <memory>
#include <vector>

class Camera;

/// <summary>
/// 描画の種類(UnityのRender Queueに相当)
/// Flush時に、Opaque → AlphaTest → Transparent の順で描かれる
/// </summary>
enum class RenderQueue {
	Opaque,       // 不透明
	AlphaTest,    // 切り抜き(discardを使うもの)
	Transparent,  // 半透明(カメラから遠い順に描く。隣り合う同じ(モデル、テクスチャ)だけ、まとめて描く)
};

/// <summary>
/// 同じモデルを大量に描くとき、Draw呼び出しを減らす(インスタンシング)ための描画手配クラス
/// Submitで「描いてほしい」を貯め、RenderSystemが、視点(カメラ)ごとにFlushして、まとめて描く
/// </summary>
class ModelBatcher
{
public:
	// 1回の描画でまとめられる最大数
	// Engine/Shaders/Object3d.hlsli の MAX_INSTANCE と、必ず同じ値にすること
	static constexpr uint32_t kMaxInstancePerDraw = 256;

	// 1フレームで使える、行列・Materialの書き込み用バッファの大きさ
	// 足りなくなったら、この数字を増やす
	static constexpr size_t kPoolSizeBytes = 4 * 1024 * 1024;

	static ModelBatcher* GetInstance();
	static void Terminate();

	/// <summary>
	/// 書き込み用バッファの生成(Engine初期化時に呼ぶ)
	/// </summary>
	void Initialize();

	/// <summary>
	/// 毎フレームの頭に呼ぶ(貯めた注文と、バッファの使用量をリセットする)
	/// </summary>
	void Reset();

	/// <summary>
	/// 「このモデルを、この位置に、描いてほしい」という注文を出す(その場では描かない)
	/// WorldTransformとMaterialは、EndFrameまで生きている必要がある
	/// TransferMatrix()は、EndFrameより前に呼んでおくこと
	/// </summary>
	/// <param name="model">描くモデル</param>
	/// <param name="worldTransform">ワールドトランスフォーム</param>
	/// <param name="material">マテリアル。nullptrなら、各メッシュ自身のMaterialを使う</param>
	/// <param name="textureHandle">差し替えるテクスチャ。-1なら、各メッシュ自身のテクスチャを使う</param>
	/// <param name="queue">描画の種類</param>
	void Submit(ObjModel* model, const WorldTransform& worldTransform,
		const Material* material = nullptr, int textureHandle = -1,
		RenderQueue queue = RenderQueue::Opaque);

	/// <summary>
	/// 貯めた注文を、指定のカメラで、まとめて描く(RenderSystemから呼ばれる)
	/// 注文は、描いたあとも残る(フレームの頭のResetで空になる)ので、別のカメラで、もう一度描ける
	/// </summary>
	void Flush(const Camera& camera);

private:
	static std::unique_ptr<ModelBatcher> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class ModelBatcher;
	};
	explicit ModelBatcher(ConstructorKey) {}

private:
	~ModelBatcher() = default;
	ModelBatcher(const ModelBatcher&) = delete;
	ModelBatcher& operator=(const ModelBatcher&) = delete;
	friend std::default_delete<ModelBatcher>; // unique_ptrがprivateデストラクタを呼べるようにする

	// 注文1件ぶん
	struct Request {
		ObjModel* model = nullptr;
		const WorldTransform* worldTransform = nullptr;
		const Material* material = nullptr;
		int textureHandle = -1;
		float distanceSq = 0.0f; // カメラまでの距離の二乗(半透明の並べ替えに使う。Flushの中で計算する)
	};

	// 1つのキューぶんの注文を、まとめて描く
	// sortByDistanceがtrueなら、カメラから遠い順に並べて描く(半透明用)
	// falseなら、(モデル、テクスチャ)が同じものを集めて、描画回数が少なくなるように並べて描く
	void FlushQueue(std::vector<Request>& requests, bool sortByDistance);

	// 同じ(モデル、テクスチャ)の注文の集まりを描く(256個ずつに区切る)
	void DrawGroup(const Request* group, size_t count);

	// 書き込み用バッファの空きから、sizeBytesぶんを確保する(256バイト境界に揃える)
	// 足りなければfalseを返す
	bool Allocate(size_t sizeBytes, void** outCpuAddress, D3D12_GPU_VIRTUAL_ADDRESS* outGpuAddress);

	static constexpr size_t kQueueCount = 3;
	std::vector<Request> requests_[kQueueCount];

	// 書き込み用バッファ(Upload Heap)本体
	Microsoft::WRL::ComPtr<ID3D12Resource> poolBuffer_;
	uint8_t* poolMapped_ = nullptr;
	D3D12_GPU_VIRTUAL_ADDRESS poolGpuAddress_ = 0;
	size_t poolOffset_ = 0; // 今フレームで、ここまで使った

	// 今回のFlushで使うカメラ(所有はしない)。Flushの頭で、引数のカメラを入れ直す
	const Camera* camera_ = nullptr;
};

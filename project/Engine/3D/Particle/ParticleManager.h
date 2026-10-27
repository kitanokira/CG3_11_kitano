#pragma once
#include "Base/ComPtr.h"
#include "Math/DirectStruct.h"      // VertexData, Matrix4x4, Vector4
#include "Math/Transform.h"
#include "Collision/CollisionShapes.h"
#include <d3d12.h>
#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>

/// <summary>
/// 板ポリの粒を、グループ(テクスチャ1枚につき1つ)ごとに、インスタンシングで描くクラス
/// 粒の更新・描画は、Engine::EndFrameが自動で行う。ゲーム側は、グループを作り、ParticleEmitterを置くだけ
/// </summary>
class ParticleManager
{
public:
	static ParticleManager* GetInstance();
	static void Terminate();

	// 範囲内の粒に、一定の加速度を与える場(風や重力など)。全グループに効く
	struct AccelerationField {
		Vector3 acceleration{ 15.0f, 0.0f, 0.0f };
		Collision::AABB area{ { -1.0f, -1.0f, -1.0f },{ 1.0f, 1.0f, 1.0f } };
	};

	// 1グループで描ける最大数(バッファの大きさ)。足りなければ増やすだけでよい
	static constexpr uint32_t kMaxInstance = 1024;

	// 粒1つを作る時の性質(Emit に渡す)。初期値は、これまでの動きと同じ
	struct EmitParams {
		//大きさ: min ~ max の間でランダム
		float scaleMin = 1.0f;
		float scaleMax = 1.0f;
		//寿命(秒): min ~ max の間でランダム
		float lifeMin = 10.0f;
		float lifeMax = 11.0f;
		//発生位置のずれ: 基準位置に、min ~ max の間のランダムな値を足す(軸ごと)
		Vector3 offsetMin{ -1.0f, -1.0f, -1.0f };
		Vector3 offsetMax{ 1.0f, 1.0f, 1.0f };
		//最初の速度: min ~ max の間でランダム(軸ごと)
		Vector3 velocityMin{ -1.0f, -1.0f, -1.0f };
		Vector3 velocityMax{ 1.0f, 1.0f, 1.0f };
		//毎秒、速度に足す値(下へ落とす、上へ浮かせる、など)。初期値は、動かさない
		Vector3 acceleration{ 0.0f, 0.0f, 0.0f };
		//色: randomColor が true なら、粒ごとにランダムな色(これまでの動き)。false なら、color を使う
		bool randomColor = true;
		Vector4 color{ 1.0f, 1.0f, 1.0f, 1.0f };
		//寿命の終わりでの、大きさの割合(1.0: 変わらない、0.0: 消える時に、大きさが 0 になる)
		float endScaleRatio = 1.0f;
	};

	/// <summary>
	/// 板ポリの頂点バッファを作る(Engine::Initializeで、1回だけ呼ぶ)
	/// </summary>
	void Initialize();

	/// <summary>
	/// パーティクルグループを作る(名前をキーにして登録する。同じ名前は2回作れない)
	/// テクスチャの読み込みと、グループ専用の粒の配列バッファ・SRVの作成を行う
	/// </summary>
	void CreateParticleGroup(const std::string& name, const std::string& textureFilePath);

	/// <summary>
	/// 指定したグループに、粒をcount個発生させる(positionは基準位置。そこからランダムにずらす)
	/// </summary>
	void Emit(const std::string& name, const Vector3& position, uint32_t count);
	void Emit(const std::string& name, const Vector3& position, uint32_t count, const EmitParams& params);

	/// <summary>
	/// 全グループの粒を動かし、GPU用バッファに詰める(Engine::EndFrameから呼ばれる)
	/// </summary>
	void Update(float deltaTime);

	/// <summary>
	/// 全グループを描く。1グループにつき、DrawCallは1回(Engine::EndFrameから呼ばれる)
	/// </summary>
	void Draw();

	/// <summary>
    /// パーティクルグループを削除する(シーンのFinalizeで、自分が作ったグループを片付けるために使う)
    /// 注意: SRVの番号は、SrvManagerにFreeがないので戻らない(将来の課題)
    /// </summary>
	void RemoveParticleGroup(const std::string& name);


	// trueなら、板が常にカメラのほうを向く(ビルボード)
	bool useBillboard_ = true;

	AccelerationField accelerationField_;
	bool useField_ = false;

private:
	static std::unique_ptr<ParticleManager> sInstance_;

	ParticleManager() = default;
	~ParticleManager() = default;
	ParticleManager(const ParticleManager&) = delete;
	ParticleManager& operator=(const ParticleManager&) = delete;
	friend std::default_delete<ParticleManager>; // unique_ptrがprivateデストラクタを呼べるようにする

	// CPU側で粒の「挙動」を管理するためのデータ(GPUには渡さない)
	struct Particle {
		Transform transform;   // 位置・回転・拡大
		Vector3 velocity;      // 速度(m/s)
		Vector4 color;         // 色(aは寿命で上書きする)
		float lifeTime;        // 生きていられる時間(秒)
		float currentTime;     // 生まれてからの経過時間(秒)

		Vector3 acceleration;  // 毎秒、速度に足す値
		float startScale;      // 生まれた時の大きさ
		float endScaleRatio;   // 寿命の終わりでの、大きさの割合
	};

	// GPUに渡す、粒1個ぶんのデータ。Particle.VS.hlslのParticleForGPUと同じ並び
	struct ParticleForGPU {
		Matrix4x4 world;
		Vector4 color;
	};

	static_assert(sizeof(ParticleForGPU) == 80, "Particle.VS.hlslのParticleForGPUと大きさが違う");

	// テクスチャ1枚ぶんの、粒のまとまり
	struct ParticleGroup {
		std::string textureFilePath;                              // マテリアルデータ: テクスチャのパス
		int textureHandle = -1;                                   // TextureManagerのハンドル(SRVは、Draw時にここから引く)
		std::list<Particle> particles;                            // 生きている粒
		ComPtr<ID3D12Resource> instancingResource;                // 粒の配列(Upload Heap。Mapしたまま持つ)
		ParticleForGPU* instancingData = nullptr;                 // 書き込み用のポインタ
		D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU{};     // 粒の配列を指すSRV(VertexShaderのt0)
		uint32_t numInstance = 0;                                 // 今フレーム描く数
	};

	// 粒を1つ作る(translateは、発生場所の基準位置。そこからランダムにずらす)
	static Particle MakeNewParticle(const Vector3& translate, const EmitParams& params);

	// グループ名をキーにして、複数のグループを持つ
	std::unordered_map<std::string, ParticleGroup> particleGroups_;

	// 板ポリ(6頂点)。全グループで共通
	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
};
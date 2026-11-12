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

class Camera;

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
	/// パーティクルグループを削除する(シーンのFinalizeで、自分が作ったグループを片付けるために使う)
	/// SRVの番号は、SrvManager::Freeで返す(GPUが使い終わるまで、再利用は遅れる)
	/// </summary>
	void RemoveParticleGroup(const std::string& name);

	/// <summary>
	/// 指定したグループに、粒をcount個発生させる(positionは基準位置。そこからランダムにずらす)
	/// </summary>
	void Emit(const std::string& name, const Vector3& position, uint32_t count);

	/// <summary>
	/// 全グループの粒を動かし、GPU用バッファに詰める(Engine::EndFrameから呼ばれる)
	/// </summary>
	void Update(float deltaTime);

	/// <summary>
	/// 全グループを、指定のカメラから見た絵として描く。1グループにつき、DrawCallは1回(RenderSystemが、視点ごとに呼ぶ)
	/// </summary>
	void Draw(const Camera& camera);

	// trueなら、板が常にカメラのほうを向く(ビルボード。向きは、描くときに、頂点シェーダーが、視点ごとに決める)
	bool useBillboard_ = true;

	AccelerationField accelerationField_;
	bool useField_ = false;

private:
	static std::unique_ptr<ParticleManager> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class ParticleManager;
	};
	explicit ParticleManager(ConstructorKey) {}

private:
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
	};

	// GPUに渡す、粒1個ぶんのデータ。Particle.VS.hlslのParticleForGPUと同じ並び
	struct ParticleForGPU {
		Matrix4x4 world;
		Vector4 color;
		uint32_t useBillboard;   // 1なら、頂点シェーダーが、描くカメラのほうへ板を向ける(HLSLのboolは4バイトなので、uint32_t)
		float padding[3];        // 16バイトの区切りに揃える
	};
	static_assert(sizeof(ParticleForGPU) == 96, "Particle.VS.hlslのParticleForGPUと大きさが違う");

	// テクスチャ1枚ぶんの、粒のまとまり
	struct ParticleGroup {
		std::string textureFilePath;                              // マテリアルデータ: テクスチャのパス
		int textureHandle = -1;                                   // TextureManagerのハンドル(SRVは、Draw時にここから引く)
		std::list<Particle> particles;                            // 生きている粒
		ComPtr<ID3D12Resource> instancingResource;                // 粒の配列(Upload Heap。Mapしたまま持つ)
		ParticleForGPU* instancingData = nullptr;                 // 書き込み用のポインタ
		uint32_t srvIndex = 0;                                    // SrvManagerから確保したSRVの番号(グループを消すときに、Freeで返す)
		D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU{};     // 粒の配列を指すSRV(VertexShaderのt0)
		uint32_t numInstance = 0;                                 // 今フレーム描く数
	};

	// 粒を1つ作る(translateは、発生場所の基準位置。そこからランダムにずらす)
	static Particle MakeNewParticle(const Vector3& translate);

	// グループ名をキーにして、複数のグループを持つ
	std::unordered_map<std::string, ParticleGroup> particleGroups_;

	// 板ポリ(6頂点)。全グループで共通
	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
};
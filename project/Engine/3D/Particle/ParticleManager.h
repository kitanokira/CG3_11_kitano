#pragma once
#include "Base/ComPtr.h"
#include "Graphics/Pipeline/BlendMode.h"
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

	/// <summary>
	/// グループの設計図(どんな粒を、どう出すか)。グループごとに1つ。粒1個の状態(Particle)とは別物
	/// 同じグループに依頼を出すエミッターは、すべて、この設計図で粒が作られる(ImGuiで1回直せば、全部に効く)
	/// 初期値は、設計図を導入する前の動きと同じ(寿命10〜11秒、ランダムな色、だんだん透明になる)
	/// </summary>
	struct ParticleGroupSettings {
		// ── 粒が生まれるときに決まる(すでにいる粒には、効かない)──
		Vector3 spawnRange{ 1.0f, 1.0f, 1.0f };        // 発生位置を、エミッターの位置から、この範囲(±)でずらす
		Vector3 velocityMin{ -1.0f, -1.0f, -1.0f };    // 速さの範囲(m/s。成分ごとに、範囲の中から決まる)
		Vector3 velocityMax{ 1.0f, 1.0f, 1.0f };
		float lifeTimeMin = 10.0f;                      // 寿命(秒)の範囲。粒ごとに、範囲の中から決まる
		float lifeTimeMax = 11.0f;
		bool randomRotateZ = true;                      // true: 粒ごとに、Z回転(板の傾き)をランダムに決める。false: 傾けない(板を、きれいに並べたいとき)
		bool useRadialVelocity = false;                 // true: 横(XZ)の速度を「角度(0〜360度) × 速さ」で決める = 上から見て円形に広がる(水しぶき・花火向き)。
		                                                //       縦(Y)は velocityMin.y〜velocityMax.y。false: x, y, z を別々に決める(上から見ると四角く広がる)
		float radialSpeedMin = 2.0f;                    // useRadialVelocity のときの、横に広がる速さの範囲(最小を大きくすると、真ん中が空いてリング状になる)
		float radialSpeedMax = 4.0f;

		// ── 生きている間、ずっと効く ──
		Vector3 gravity{ 0.0f, 0.0f, 0.0f };            // 粒の速度に、毎秒この分を足す(重力なら y をマイナスに。上へ飛んだ粒が、弧を描いて落ちる)。0 = まっすぐ飛び続ける

		// ── 毎フレーム計算する(生きている粒にも、すぐ効く)。寿命の進み具合(0〜1)で、始まり → 終わりへ、なめらかに変わる ──
		float startSize = 1.0f;                         // 生まれたときの大きさ
		float endSize = 1.0f;                           // 寿命が尽きるときの大きさ
		bool useRandomColor = true;                     // true: 粒ごとにランダムな色(アルファだけ、下の色を使う)。false: 下の色の始まり → 終わり
		Vector4 startColor{ 1.0f, 1.0f, 1.0f, 1.0f };   // 生まれたときの色
		Vector4 endColor{ 1.0f, 1.0f, 1.0f, 0.0f };     // 寿命が尽きるときの色(アルファ0 = 消える)

		// ── 描き方 ──
		BlendMode blendMode = kBlendModeNormal;         // このグループの粒の、ブレンド(Add = 発光、Normal = 通常の半透明)。グループごとに変えられる
	};

	// 1グループで描ける最大数の、初期値(CreateParticleGroupの引数で、グループごとに変えられる)
	static constexpr uint32_t kDefaultMaxInstance = 4096;

	/// <summary>
	/// 板ポリの頂点バッファを作る(Engine::Initializeで、1回だけ呼ぶ)
	/// </summary>
	void Initialize();

	/// <summary>
	/// パーティクルグループを作る(名前をキーにして登録する。同じ名前は2回作れない)
	/// 作るのは、「効果の種類」ごとに1つ(エミッターの数だけ作らない。SRVは全体で256個しかない)
	/// テクスチャの読み込みと、グループ専用の粒の配列バッファ・SRVの作成を行う
	/// </summary>
	/// <param name="maxInstance">このグループで、同時に生きていられる粒の最大数(1粒96バイトのバッファを、この数だけ確保する)。超えると、新しい粒は出ない</param>
	void CreateParticleGroup(const std::string& name, const std::string& textureFilePath, uint32_t maxInstance = kDefaultMaxInstance);

	/// <summary>
	/// グループの設計図を取り出す(そのまま書き換えてよい。作っていない名前だと、assertで止まる)
	/// </summary>
	ParticleGroupSettings& GetSettings(const std::string& name);

	/// <summary>
	/// ImGuiで、全グループの設計図と、粒の数を表示・編集する(現在のImGuiの窓の中に出る。USE_IMGUIが無いときは、何もしない)
	/// </summary>
	void DrawImGui();

	/// <summary>
	/// 全グループの設計図を、JSONファイルに保存する(保存先のフォルダがなければ作る。同じ名前のファイルは上書き)
	/// </summary>
	/// <returns>書けたら true</returns>
	bool SaveSettings(const std::string& path);

	/// <summary>
	/// JSONファイルから、設計図を読み込む。反映されるのは、すでに CreateParticleGroup で作ってあるグループだけ
	/// (だから、グループを作ったあとに呼ぶこと。ファイルにあって、作っていないグループは、無視する)
	/// ファイルがない・壊れている場合は、何も変えずに false を返す(止まらない)。ファイルにない項目は、初期値になる
	/// </summary>
	/// <returns>ファイルを読めて、形が正しければ true</returns>
	bool LoadSettings(const std::string& path);

	// 設計図の保存先(ImGuiの Save / Load ボタンが使う)。アプリが、好きなパスに変えてよい
	std::string settingsFilePath = "Data/particles.json";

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

	//=====粒1個ぶんのデータ=====//
	// 粒1個の、今の状態(CPU側。GPUには渡さない)。生きている粒の数だけある
	// 設計図(ParticleGroupSettings)の範囲から、生まれるときに決まった値と、今の位置・経過時間を持つ
	struct Particle {
		Transform transform;   // 位置・回転・拡大(拡大は、毎フレーム、設計図の大きさから計算する)
		Vector3 velocity;      // 速度(m/s)
		Vector4 color;         // ランダムな色のときの、この粒の色(アルファは、Updateが、設計図から計算する)
		float lifeTime;        // この粒が、生きていられる時間(秒。設計図の範囲から、1つ決まった値)
		float currentTime;     // 生まれてからの経過時間(秒)
	};

	// GPUに渡すParticle.VS.hlslのParticleForGPUと同じ並び
	struct ParticleForGPU {
		Matrix4x4 world;
		Vector4 color;
		uint32_t useBillboard;   // 1なら、頂点シェーダーが、描くカメラのほうへ板を向ける(HLSLのboolは4バイトなので、uint32_t)
		float padding[3];        // 16バイトの区切りに揃える
	};
	static_assert(sizeof(ParticleForGPU) == 96, "Particle.VS.hlslのParticleForGPUと大きさが違う");

	// テクスチャ1枚ぶんの、粒のまとまり
	struct ParticleGroup {
		ParticleGroupSettings settings;                           // 設計図(このグループの粒は、すべて、これで作られる)
		uint32_t capacity = kDefaultMaxInstance;                  // 同時に生きていられる最大数(粒の配列バッファの大きさ)
		std::string textureFilePath;                              // マテリアルデータ: テクスチャのパス
		int textureHandle = -1;                                   // TextureManagerのハンドル(SRVは、Draw時にここから引く)
		std::list<Particle> particles;                            // 生きている粒
		ComPtr<ID3D12Resource> instancingResource;                // 粒の配列(Upload Heap。Mapしたまま持つ)
		ParticleForGPU* instancingData = nullptr;                 // 書き込み用のポインタ
		uint32_t srvIndex = 0;                                    // SrvManagerから確保したSRVの番号(グループを消すときに、Freeで返す)
		D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU{};     // 粒の配列を指すSRV(VertexShaderのt0)
		uint32_t numInstance = 0;                                 // 今フレーム描く数
	};

	// 粒を1つ作る(translateは、発生場所の基準位置。そこから、設計図の範囲でランダムにずらす)
	static Particle MakeNewParticle(const Vector3& translate, const ParticleGroupSettings& settings);

	// ImGuiの Save / Load の結果の表示用("Saved" など)
	std::string settingsMessage_;

	// グループ名をキーにして、複数のグループを持つ
	std::unordered_map<std::string, ParticleGroup> particleGroups_;

	// 板ポリ(6頂点)。全グループで共通
	ComPtr<ID3D12Resource> vertexResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
};
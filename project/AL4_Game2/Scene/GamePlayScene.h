#pragma once
#include <Engine.h>
#include "../Player/Player.h"
#include "../Enemy/Enemy.h"
#include "../Enemy/Boss.h"
#include "../Projectile/BubbleProjectile.h"
#include "../Projectile/NeedleProjectile.h"
#include "../Bubble/Bubble.h"
#include "../Effect/Explosion.h"
#include "../Util/ObjectPool.h"

// ゲームプレイシーン(仕様書の GameScene)。BUBBLE BUSTER の、ゲーム全体の進行を管理する。
// プレイヤー・敵・弾・泡を持ち、毎フレーム「入力 → 更新 → 当たり判定 → 勝ち負けの判定」の順で動かす。
// 個々の動きは、それぞれのクラス(Player / Enemy / …)の仕事。
// ここは「誰と誰が当たったら、何が起きるか」を決める(泡弾 × 敵 = 捕獲、針 × 泡 = 爆発と連鎖、など)。
class GamePlayScene : public BaseScene {
public:
	// 最初に1回だけ: 読み込みと生成
	void Initialize() override;

	// 毎フレーム: 更新
	void Update() override;

	// 毎フレーム: 描画の登録(モデル・水・空は、エンジンが自動で描く。ここは、確認用の線だけ)
	void Draw() override;

private:
	// ゲームの進み具合
	enum class Phase {
		Playing,     // プレイ中
		GameClear,   // ボスを倒した
		GameOver,    // プレイヤーのHPが0になった
	};

	// ── Initialize の中身 ──
	void InitializeStage();    // 海面・空・ライト
	void InitializeCamera();   // カメラ

	// ── Update の中身(UpdateGame が、上から順に呼ぶ) ──
	void UpdateGame(float deltaTime);          // プレイ中の1フレーム
	void UpdateAim();                          // マウスで狙う点を求める
	void UpdateShooting();                     // プレイヤーの攻撃(泡弾・針を出す)
	void UpdateEnemySpawn(float deltaTime);    // 通常敵を、一定の間隔で出す
	void UpdateObjects(float deltaTime);       // 敵・弾・泡・演出を動かす
	void CheckCollisions();                    // 当たり判定
	void UpdatePhase();                        // ボスの出現と、クリア・ゲームオーバーの判定
	void UpdateCamera();                       // カメラを、プレイヤーについていかせる

	// ── 泡の爆発 ──

	/// <summary>
	/// 泡を破裂させて、連鎖爆発を起こす(爆発の範囲にある泡も、次々に破裂する)
	/// </summary>
	/// <param name="firstBubble">針が当たった、最初の泡</param>
	void ExplodeChain(Bubble* firstBubble);

	/// <summary>
	/// 爆発1回ぶん: 範囲の中の敵とボスに、ダメージを与える
	/// </summary>
	void ApplyExplosionDamage(const Vector3& center, float damage);

	/// <summary>
	/// 中の敵が倒された泡を、消す(爆発のあとに呼ぶ)
	/// </summary>
	void RemoveEmptyBubbles();

#ifdef USE_IMGUI
	void DrawImGui();             // 状態の表示と、確認用の操作
	void DrawDebugColliders();    // 当たり判定の球を、線で描く
	bool showColliders_ = false;  // 当たり判定を表示するか
#endif

	// ── カメラ・ライト ──
	// カメラ(CameraManagerに1台も登録されていないと、描画のassertで止まる)
	Camera camera_;
	DebugCamera debugCamera_;          // Spaceで切り替え(ImGuiありの構成だけ)
	bool isDebugCameraActive_ = false;

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.3f, -1.0f, 0.4f };   // 光が進む向き(ななめ上から)
	float   lightIntensity_ = 1.0f;

	// ── 舞台 ──
	Water water_;           // 海面(見た目だけ。波や水流は、ゲームの動きに影響しない)
	Skysphere skysphere_;   // 空

	// ── ゲームの登場物 ──
	Player player_;
	Boss boss_;
	// 使い回すもの(最初にまとめて作る。IsActive() が true のものだけが、出ている)
	ObjectPool<Enemy> enemies_;
	ObjectPool<BubbleProjectile> bubbleProjectiles_;
	ObjectPool<NeedleProjectile> needleProjectiles_;
	ObjectPool<Bubble> bubbles_;
	ObjectPool<Explosion> explosions_;

	// ── ゲームの進行 ──
	Phase phase_ = Phase::Playing;
	Vector3 aimPoint_ = { 0.0f, 0.0f, 10.0f };   // 狙う点(マウスカーソルが指している、水面上の点)
	float enemySpawnTimer_ = 0.0f;               // 次の敵が出るまでの残り秒
	int killCount_ = 0;                          // 倒した通常敵の数
	bool hasBossAppeared_ = false;               // ボスが、もう出現したか
	int lastChainCount_ = 0;                     // 最後の爆発の連鎖数(確認用の表示)
};

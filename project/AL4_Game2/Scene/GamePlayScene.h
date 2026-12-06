#pragma once
#include <Engine.h>
#include "../Player/Player.h"
#include "../Enemy/EnemyManager.h"
#include "../Enemy/Boss.h"
#include "../Projectile/BubbleProjectile.h"
#include "../Projectile/NeedleProjectile.h"
#include"../Projectile/WaterProjectile.h"
#include "../Bubble/BubbleManager.h"
#include "../Util/ObjectPool.h"
#include"../Util/RangeIndicator.h"
#include"../Util/FollowCamera.h"
#include "../UI/PlayHud.h"
#include "../UI/GameEndSequence.h"
#include "../Stage/RockWall.h"

// ゲームプレイシーン(仕様書の GameScene)。BUBBLE BUSTER の、ゲーム全体の進行を管理する。
// プレイヤー・敵・弾・泡を持ち、毎フレーム「入力 → 更新 → 当たり判定 → 勝ち負けの判定」の順で動かす。
// 個々の動きは、それぞれのクラス(Player / Enemy / …)の仕事。
// ここは「誰と誰が当たったら、何が起きるか」を決める(泡弾 × 敵 = 捕獲、針 × 泡 = 爆発と連鎖、など)。
class GamePlayScene : public BaseScene {
public:
	// 最初に1回だけ: 読み込みと生成
	void Initialize() override;

	void Finalize() override;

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
	void UpdateAim();                          // マウスか右スティックで、狙う点を求める 
	void UpdateShooting();                     // プレイヤーの攻撃(泡弾・針を出す)
	void UpdateObjects(float deltaTime);       // 敵・弾・泡・演出を動かす
	void SpawnBossShots();
	void CheckCollisions();                    // 当たり判定
	void UpdatePhase();                        // ボスの出現と、クリア・ゲームオーバーの判定
	void UpdateCamera();                       // カメラを、プレイヤーについていかせる
	void UpdateEnding(float deltaTime);                       //終わりの演出の間の更新

	/// <summary>
	/// 泡を割る: BubbleManager に連鎖を計算させ、起きた爆発を、敵とボスに渡す
	/// </summary>
	/// <param name="bubble">針が当たった泡</param>
	void PopBubble(Bubble* bubble);

#ifdef USE_IMGUI
	void DrawImGui();             // 状態の表示と、確認用の操作
	void DrawDebugColliders();    // 当たり判定の球を、線で描く
	bool showColliders_ = false;  // 当たり判定を表示するか
#endif

	// ── カメラ・ライト ──
	// カメラ(CameraManagerに1台も登録されていないと、描画のassertで止まる)
	Camera camera_;
	FollowCamera followCamera_;        // 船の後ろから見下ろすカメラ
	DebugCamera debugCamera_;          // Spaceで切り替え(ImGuiありの構成だけ)
	bool isDebugCameraActive_ = false;

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.3f, -1.0f, 0.4f };   // 光が進む向き(ななめ上から)
	float   lightIntensity_ = 1.0f;

	// ── 舞台 ──
	Water water_;           // 海面(見た目だけ。波や水流は、ゲームの動きに影響しない)
	Skysphere skysphere_;   // 空
	RockWall rockWall_;     // 動ける範囲の周りの岩

	// ── ゲームの登場物 ──
	Player player_;
	Boss boss_;
	EnemyManager enemyManager_;     // 通常敵(出現・移動・爆発のダメージ)
	BubbleManager bubbleManager_;   // 泡と爆発(捕獲・連鎖・爆発の演出)
	// 使い回すもの(最初にまとめて作る。IsActive() が true のものだけが、出ている)
	ObjectPool<BubbleProjectile> bubbleProjectiles_;
	ObjectPool<NeedleProjectile> needleProjectiles_;
	ObjectPool<WaterProjectile> waterProjectiles_;

	// 攻撃や爆発の範囲の表示。シーンが持ち、使うクラスにポインタを渡す
	RangeIndicator rangeIndicator_;

	// プレイ画面の UI(HP・針のインターバル・ボスの HP)
	PlayHud hud_;
	GameEndSequence endSequence_;   //クリアゲームオーバーの演出

	// ── ゲームの進行 ──
	Phase phase_ = Phase::Playing;
	Vector3 aimPoint_ = { 0.0f, 0.0f, 10.0f };   // マウス: 狙う点(マウスカーソルが指している、水面上の点)
	bool isPadAim_ = false;                      // Pad: 今、右スティックで狙っているか
	int killCount_ = 0;                          // 倒した通常敵の数
	bool hasBossAppeared_ = false;               // ボスが、もう出現したか
	int lastChainCount_ = 0;                     // 最後の爆発の連鎖数(確認用の表示)
};

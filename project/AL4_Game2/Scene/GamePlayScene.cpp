#include "GamePlayScene.h"
#include "../GameConfig.h"
#include "../Enemy/BossConfig.h"
#include "../Player/PlayerConfig.h"
#include "../Util/GameUtil.h"
#include "../Util/MouseAim.h"
#include"../Util/PadAim.h"
#include "../Util/GameAssets.h"
#include "../Util/GameSound.h"
#include "GameResult.h"
#include <cmath>
#include <numbers>
#include <vector>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

/*==================================================
　　　　　初期化
===================================================*/

void GamePlayScene::Initialize() {
	GameSound::PlayBGM(SoundId::BgmGamePlay);

	// ── モデル(起動時に GameAssets が読み込み済み。呼び名で取り出すだけ) ──
	ObjModel* boatModel = GameAssets::GetModel(ModelId::Boat);
	ObjModel* cannonModel = GameAssets::GetModel(ModelId::Cannon);
	ObjModel* fishModel = GameAssets::GetModel(ModelId::Fish);
	ObjModel* bubbleModel = GameAssets::GetModel(ModelId::Bubble);

	ObjModel* circleModel = GameAssets::GetModel(ModelId::Circle);
	ObjModel* squareModel = GameAssets::GetModel(ModelId::Square);

	InitializeStage();

	rangeIndicator_.Initialize(circleModel, squareModel);

	// ── プレイヤーとボス(1つずつ) ──
	player_.Initialize(boatModel, cannonModel);
	boss_.Initialize(fishModel, &rangeIndicator_);   // サメのモデルができるまでは、魚を大きくして代用する

	//　敵と泡(それぞれのマネージャーが使いまわす分をまとめる)
	enemyManager_.Initialize(fishModel);
	bubbleManager_.Initialize(bubbleModel, &rangeIndicator_);

	// ── 使い回すもの(ここで全部作っておき、ゲーム中は、作ったり壊したりしない) ──
	bubbleProjectiles_.Create(BubbleShotConfig::kPoolSize, bubbleModel);
	needleProjectiles_.Create(NeedleConfig::kPoolSize, bubbleModel);       // 針のモデルができるまでは、泡の球を細長くして代用する
	waterProjectiles_.Create(BossConfig::Splash::kShotPoolSize, bubbleModel);

	InitializeCamera();

	hud_.Initialize();

	endSequence_.Initialize();
}

void GamePlayScene::InitializeStage() {
	// ── 海面(エンジンの Water)。板のモデルを、寝かせて、大きく広げる ──
	water_.SetModel(GameAssets::GetModel(ModelId::WaterPlane));
	const float waterSize = FieldConfig::kWaterHalfSize;   // 板のモデルは ±1 の大きさなので、拡大率 = 中心から端までの長さ
	water_.transform.scale_ = { waterSize, waterSize, waterSize };
	water_.transform.rotation_.x = std::numbers::pi_v<float> / 2.0f;   // 立っている板を、90度倒して、水平にする
	water_.transform.translation_ = { 0.0f, 0.0f, 0.0f };              // 水面の高さは y = 0
	water_.params.color = ColorCodeToVector4(0x01224CFF);              // 0xRRGGBBAA。水っぽい青
	// 法線マップ(波の模様)。sRGB にしない設定は、GameAssets の登録表に書いてある
	water_.SetNormalMap(GameAssets::GetTexture(TextureId::WaterNormal));
	water_.EnableReflection();

	//細かい値調整
	water_.params.reflectivity = 0.676f;
	water_.params.normalStrength = 0.852f;
	water_.params.tiling = 0.1f;
	water_.params.flowSpeed = 0.05f;
	water_.params.reflectionDistortion = 0.08f;

	// ── 空。同じ画像を、水面への映り込み(環境マップ)にも使う ──
	const uint32_t skyTexture = GameAssets::GetTexture(TextureId::SkyBackground);
	skysphere_.SetTexture(skyTexture);
	Engine::SetEnvironmentMap(static_cast<int>(skyTexture));   // この関数は int を受け取る

	// ── 動ける範囲の周りの岩 ──
	rockWall_.Initialize(GameAssets::GetModel(ModelId::Rock));
}

void GamePlayScene::InitializeCamera() {
	camera_.Initialize();
	camera_.SetFarClip(CameraConfig::kFarClip);
	debugCamera_.Initialize();

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	// (Cameraは、デストラクタがCameraManagerへの登録を解除するので、Finalizeでの後始末はいらない)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());

	//船のすぐ後ろに置き、行列を作っておく(最初のフレームから、マウスで狙う計算ができるように)
	followCamera_.Initialize(&camera_, player_.GetPosition(), player_.GetYaw());
}

// 後片付け(シーンが切り替わる直前に呼ばれる)
// - エンジンに名前で登録したもの(パーティクルのグループ)だけ、ここで消す
void GamePlayScene::Finalize() {
	boss_.Finalize();
	player_.Finalize();
	bubbleManager_.Finalize();
}

/*==================================================
　　　　　更新
===================================================*/

void GamePlayScene::Update() {

	rangeIndicator_.Reset();

#ifdef USE_IMGUI
	// デバッグカメラの切り替え
	if (Input::IsKeyTrigger(DIK_SPACE)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
		// 描画に使うカメラを切り替える
		CameraManager::GetInstance()->SetActiveCamera(isDebugCameraActive_ ? "debug" : "main");
	}
#endif


	if (phase_ == Phase::Playing) {
		UpdateGame(TimeManager::GetDeltaTime());
	}
	else{
		UpdateEnding(TimeManager::GetDeltaTime());
	}

	UpdateCamera();
	hud_.Update(TimeManager::GetDeltaTime(), player_, boss_, killCount_);   // UI のゲージの量を、プレイヤーとボスの今の状態に合わせる
	water_.Update();   // 水の行列と値を、GPUへ送る(波のアニメーションも、ここで進む)

	// ライト
	Engine::SetDirectionalLight(lightColor_, Normalize(lightDirection_), lightIntensity_);

#ifdef USE_IMGUI
	DrawImGui();
#endif
}

void GamePlayScene::UpdateGame(float deltaTime) {
	// ① 入力: 狙う点を求めて、プレイヤーを動かし、弾を出す
	UpdateAim();
	player_.Update(deltaTime, aimPoint_);
	UpdateShooting();

	// ②全部の物を動かす
	UpdateObjects(deltaTime);

	// ③ 動かした結果、当たっているものを調べる
	CheckCollisions();

	// ④ ボスの出現と、勝ち負けの判定
	UpdatePhase();
}

void GamePlayScene::UpdateEnding(float deltaTime) {
	//時間割は、本当の時間で進める
	endSequence_.Update(deltaTime);
	UpdateObjects(deltaTime*endSequence_.GetTimeScale());

	//爆発の瞬間(この1フレームだけ　true。Updateのすぐあとに見る)
	if (endSequence_.IsExplodeTiming()) {
		boss_.Explode();
	}

	//暗くなりきった、リザルトへ
	if (endSequence_.IsFinished()) {
		SceneManager::GetInstance()->ChangeScene("RESULT");
	}
}

void GamePlayScene::UpdateAim() {
	//右スティックを倒している→パッドで狙う
	Vector3 padDirection = { 0.0f,0.0f,0.0f };
	if (PadAim::GetDirection(followCamera_.GetYaw(), padDirection)) {
		isPadAim_ = true;
		aimPoint_ = player_.GetPosition() + padDirection * AimConfig::kPadAimDistance;
		return;
	}

	// マウスを動かした → マウスで狙うのに戻す
	const MouseMove mouseMove = Input::GetMouseMove();
	if (mouseMove.x != 0 || mouseMove.y != 0) {
		isPadAim_ = false;
	}

	// パッドで狙っていて、スティックを離した → 今の大砲の向きのまま   
    //(何もしないと、前のフレームの点が残り、船が動くと、狙いがずれていく)
	if (isPadAim_) {
		aimPoint_ = player_.GetPosition() + player_.GetAimDirection() * AimConfig::kPadAimDistance;
		return;
	}


	// 今、画面を映しているカメラから見て、マウスカーソルが指している水面(y = 0)の点を求める
	const Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
	Vector3 point = { 0.0f, 0.0f, 0.0f };
	if (camera != nullptr && MouseAim::GetPointOnPlane(*camera, 0.0f, point)) {
		aimPoint_ = point;
	}
	// 求められなかったときは、前のフレームの点を、そのまま使う
}

void GamePlayScene::UpdateShooting() {
	bool canUseMouse = true;
#ifdef USE_IMGUI
	// マウスが ImGui の窓の上にあるときは、撃たない(窓を操作するクリックで、弾が出ないように)
	canUseMouse = !ImGui::GetIO().WantCaptureMouse;
#endif

	// 泡弾: プレイヤーが「撃つ」と決めたら、空いている弾を1つ探して、撃つ
	if (player_.TryFireBubble(canUseMouse)) {
		if (BubbleProjectile* shot = bubbleProjectiles_.FindInactive()) {
			shot->Fire(player_.GetMuzzlePosition(), player_.GetAimDirection());
			GameSound::PlaySE(SoundId::SeBubbleShot);
		}
	}

	// 針: 同じ(クールタイムは、Player::TryFireNeedle の中で管理している)
	if (player_.TryFireNeedle(canUseMouse)) {
		if (NeedleProjectile* needle = needleProjectiles_.FindInactive()) {
			needle->Fire(player_.GetMuzzlePosition(), player_.GetAimDirection());
			GameSound::PlaySE(SoundId::SeNeedle);
		}
	}
}


void GamePlayScene::UpdateObjects(float deltaTime) {
	const Vector3& playerPosition = player_.GetPosition();

	enemyManager_.Update(deltaTime, playerPosition);   // 敵の出現と移動
	boss_.Update(deltaTime, playerPosition);
	SpawnBossShots();

	for (const auto& shot : bubbleProjectiles_) {
		shot->Update(deltaTime);
	}
	for (const auto& needle : needleProjectiles_) {
		needle->Update(deltaTime);
	}

	for (const auto& water : waterProjectiles_) {
		water->Update(deltaTime);
	}

	bubbleManager_.Update(deltaTime);
}

void GamePlayScene::SpawnBossShots() {
	for (const Boss::ShotRequest& request : boss_.GetShotRequests()) {
		if (WaterProjectile* water = waterProjectiles_.FindInactive()) {
			water->Fire(request.position, request.direction);
		}
		// 空きがないときは、その弾は撃たない
	}
	// 撃ち終わったので、頼みごとを空にする(空にしないと、次のフレームにも同じ弾が出る)
	boss_.ClearShotRequests();
}

void GamePlayScene::UpdatePhase() {
	// 通常敵を、決めた数だけ倒したら、ボスが出現する(1回だけ)
	if (!hasBossAppeared_ && killCount_ >= BossConfig::kAppearKillCount) {
		hasBossAppeared_ = true;
		// プレイヤーの奥(+Z)の、画面の外に出す
		const Vector3& playerPosition = player_.GetPosition();
		boss_.Appear({ playerPosition.x, 0.0f, playerPosition.z + BossConfig::kAppearDistance });
	}

	// ボスを倒したら、ゲームクリア → リザルトへ
	if (boss_.IsDefeated()) {
		phase_ = Phase::GameClear;
		ResultData::lastResult = GameResult::Clear;           // 結果を置いてから
		endSequence_.Start(GameResult::Clear,player_.GetPosition(),boss_.GetPosition());
		return;
	}
	// プレイヤーのHPが0になったら、ゲームオーバー → リザルトへ
	if (player_.IsDead()) {
		phase_ = Phase::GameOver;
		ResultData::lastResult = GameResult::GameOver;
		boss_.StopActing();   // 演出中も UpdateObjects は動くので、ボスの攻撃(と音)をここで止める
		endSequence_.Start(GameResult::GameOver, player_.GetPosition(), player_.GetPosition());
	}
}

void GamePlayScene::UpdateCamera() {
	if (isDebugCameraActive_) {
		debugCamera_.Update(); // デバッグカメラは、自分の定数バッファへ転送まで行う
		return;
	}

	// 終わりの演出の寄りと揺れを渡す(演出していないときは、倍率 1・揺れ 0 なので、今までどおり)
	followCamera_.SetEffect(endSequence_.GetZoomRate(), endSequence_.GetShakeOffset());
	// 見る点: ゲーム中は船、演出中は演出が決めた点(船 → ボスへ移っていく)
	const Vector3 target = endSequence_.IsPlaying() ? endSequence_.GetCameraTarget() : player_.GetPosition();

	followCamera_.Update(TimeManager::GetDeltaTime(), target, player_.GetYaw());
}

/*==================================================
　　　　　当たり判定
===================================================*/

void GamePlayScene::CheckCollisions() {
	// 当たり判定は、全部「球と球」。IsCollision は、エンジンの Collision の関数(引数の型から、自動で見つかる)

	// ── 泡弾 × 敵 → 敵を泡に閉じ込める ──
	for (const auto& shot : bubbleProjectiles_) {
		if (!shot->IsActive()) {
			continue;
		}

		// ボスは捕獲できない。当たった泡弾は、消えるだけ
		if (boss_.IsActive() && IsCollision(shot->GetCollider(), boss_.GetCollider())) {
			shot->Deactivate();
			GameSound::PlaySE(SoundId::SeBossHitBubble);   // はじかれた音(効かないことを、音で知らせる)
			continue;
		}

		for (const auto& enemy : enemyManager_.GetEnemies()) {
			// 出ていない敵と、もう捕獲されている敵は、対象外
			if (!enemy->IsActive() || enemy->IsCaptured()) {
				continue;
			}
			if (!IsCollision(shot->GetCollider(), enemy->GetCollider())) {
				continue;
			}

			bubbleManager_.Capture(enemy.get()); // 泡を1つ出して、この敵を閉じ込める
			shot->Deactivate();
			break; // この泡弾は消えたので、ほかの敵は調べない
		}
	}

	// ── ② 針 × 泡 → 泡が破裂して、連鎖爆発 ──
	// (針は、敵には当たらない。敵との判定そのものを、行わない)
	for (const auto& needle : needleProjectiles_) {
		if (!needle->IsActive()) {
			continue;
		}
		for (const auto& bubble : bubbleManager_.GetBubbles()) {
			if (!bubble->IsActive() || !IsCollision(needle->GetCollider(), bubble->GetCollider())) {
				continue;
			}
			needle->Deactivate();
			PopBubble(bubble.get());
			break; // この針は消えたので、ほかの泡は調べない
		}
	}

	// ── ③ 敵 × プレイヤー → プレイヤーにダメージ ──
	// (捕獲中の敵は、攻撃できない。無敵時間は、Player::TakeDamage の中で見ている)
	for (const auto& enemy : enemyManager_.GetEnemies()) {
		if (!enemy->IsActive() || enemy->IsCaptured()) {
			continue;
		}
		if (IsCollision(enemy->GetCollider(), player_.GetCollider())) {
			enemy->OnHitPlayer(player_.GetPosition());
			player_.TakeDamage(EnemyConfig::kContactDamage);
		}
	}

	// ── ④ ボス × プレイヤー → プレイヤーにダメージ ──
	if (boss_.IsActive() && IsCollision(boss_.GetCollider(), player_.GetCollider())) {
		player_.TakeDamage(BossConfig::kContactDamage);
	}

	// ── ⑤ 水の弾 × プレイヤー → プレイヤーにダメージ ──
	// (当たった弾は消える。無敵の間に当たっても、弾は消える)
	if (boss_.IsActive()) {
		for (const auto& water : waterProjectiles_) {
			if (!water->IsActive()) {
				continue;
			}
			if (IsCollision(water->GetCollider(), player_.GetCollider())) {
				player_.TakeDamage(BossConfig::Splash::kShotDamage);
				water->Deactivate();
			}
		}
	}

}

/*==================================================
　　　　　泡の爆発と連鎖
===================================================*/

void GamePlayScene::PopBubble(Bubble* bubble) {
	//泡を割って、連鎖させる
	const std::vector<Blast>blasts = bubbleManager_.Pop(bubble);

	//奥た爆発を１つずつ、敵とボスに渡す
	for (const Blast& blast : blasts) {
		killCount_ += enemyManager_.ApplyExplosion(blast.center, blast.radius, blast.damage);

		//ボスにダメージ
		if (boss_.IsActive() &&
			IsCollision(GameUtil::MakeCollider(blast.center, blast.radius), boss_.GetCollider())
			) {
			boss_.TakeDamage(blast.damage);
		}
	}

	//泡が巻き込まれないまま、中の敵だけが倒された場合に備えて、空になった泡を消す
	bubbleManager_.RemoveEmptyBubbles();

	// 連鎖数 = 起きた爆発の数(次の爆発では、また1回目から数える)
	lastChainCount_ = static_cast<int>(blasts.size());

	// 連鎖数を画面に出す(2連鎖より少ないときは、HUD の側で何も出さない)
	hud_.ShowChain(lastChainCount_);
}

/*==================================================
　　　　　描画
===================================================*/

void GamePlayScene::Draw() {
	// モデル(Object3D)・水・空は、エンジンが自動で描く
	// UI(スプライト)は、毎フレーム描く注文を出す
	hud_.Draw();

	endSequence_.Draw();
#ifdef USE_IMGUI
	if (showColliders_) {
		DrawDebugColliders();
	}
#endif
}

#ifdef USE_IMGUI
void GamePlayScene::DrawDebugColliders() {
	// 色は 0xRRGGBBAA。線は、次のフレームで消えるので、毎フレーム登録する
	Collision::DrawDebug(player_.GetCollider(), 0x00FF00FF);   // プレイヤー: 緑

	for (const auto& enemy : enemyManager_.GetEnemies()) {
		if (enemy->IsActive()) {
			Collision::DrawDebug(enemy->GetCollider(), 0xFF0000FF);   // 敵: 赤
		}
	}
	if (boss_.IsActive()) {
		Collision::DrawDebug(boss_.GetCollider(), 0xFF00FFFF);   // ボス: 紫
	}
	for (const auto& bubble : bubbleManager_.GetBubbles()) {
		if (bubble->IsActive()) {
			Collision::DrawDebug(bubble->GetCollider(), 0x00FFFFFF);   // 泡: 水色
			// 爆発が届く範囲: 黄色
			Collision::DrawDebug(GameUtil::MakeCollider(bubble->GetPosition(), BubbleConfig::kExplosionRadius), 0xFFFF00FF);
		}
	}
	for (const auto& shot : bubbleProjectiles_) {
		if (shot->IsActive()) {
			Collision::DrawDebug(shot->GetCollider(), 0xFFFFFFFF);   // 泡弾: 白
		}
	}
	for (const auto& needle : needleProjectiles_) {
		if (needle->IsActive()) {
			Collision::DrawDebug(needle->GetCollider(), 0xFFFFFFFF);   // 針: 白
		}
	}

	for (const auto& water : waterProjectiles_) {
		if (water->IsActive()) {
			Collision::DrawDebug(water->GetCollider(), 0x3080FFFF);   // 水の弾: 青
		}
	}
}

void GamePlayScene::DrawImGui() {
	// 文字は英語にする(ImGuiに日本語フォントを読み込んでいないので、日本語は「?」になる)
	ImGui::Begin("BUBBLE BUSTER");

	// ── ゲームの状態(UIができるまでの、仮の表示) ──
	switch (phase_) {
	case Phase::Playing:
		ImGui::Text("Phase: PLAYING");
		break;
	case Phase::GameClear:
		ImGui::Text("Phase: GAME CLEAR ");
		break;
	case Phase::GameOver:
		ImGui::Text("Phase: GAME OVER  ");
		break;
	}
	ImGui::Text("HP: %d / %d", player_.GetHp(), PlayerConfig::kMaxHp);
	if (player_.GetNeedleCooldown() > 0.0f) {
		ImGui::Text("Needle: %.1f s", player_.GetNeedleCooldown());
	}
	else {
		ImGui::Text("Needle: READY");
	}
	ImGui::Text("Kills: %d  (boss appears at %d)", killCount_, BossConfig::kAppearKillCount);
	if (hasBossAppeared_) {
		ImGui::Text("Boss HP: %.1f / %.1f", boss_.GetHp(), BossConfig::kMaxHp);
		ImGui::Text("Boss state: %s", boss_.GetStateName());
	}
	ImGui::Text("Last chain: %d", lastChainCount_);

	// ── 操作説明 ──
	ImGui::Separator();
	ImGui::Text("WASD / Arrows : Move");
	ImGui::Text("Mouse         : Aim");
	ImGui::Text("Left click    : Bubble shot (hold)");
	ImGui::Text("Right click   : Needle (pops a bubble)");
	ImGui::Text("Pad: L stick = Move, R stick = Aim, ZR = Bubble, A = Needle");
	ImGui::Text("Space         : Main / Debug camera");

	// ── 確認用 ──
	ImGui::Separator();
	ImGui::Checkbox("Show colliders", &showColliders_);
	if (ImGui::Button("Restart")) {
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}
	if (!hasBossAppeared_) {
		ImGui::SameLine();
		if (ImGui::Button("Boss appear now")) {
			killCount_ = BossConfig::kAppearKillCount; // 次の UpdatePhase で、ボスが出現する
		}
	}

	water_.DrawImGui("Water");

	ImGui::End();
}
#endif

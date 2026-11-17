#include "GamePlayScene.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include "../Util/MouseAim.h"
#include <cmath>
#include <iterator>
#include <numbers>
#include <vector>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

namespace {
	// 連鎖の回数(1回目, 2回目, …)から、ダメージの倍率を求める
	float GetChainMultiplier(size_t chainCount) {
		const size_t tableSize = std::size(BubbleConfig::kChainMultipliers);
		// 表にある回数より多い連鎖は、表の最後の値を使う(5回目以降は、ずっと3.0倍)
		const size_t index = (chainCount <= tableSize) ? chainCount - 1 : tableSize - 1;
		return BubbleConfig::kChainMultipliers[index];
	}
}

/*==================================================
　　　　　初期化
===================================================*/

void GamePlayScene::Initialize() {
	// ── モデルの読み込み(同じファイルは、ModelManager が1回だけ読んで、みんなで共有する) ──
	// ゲームが読むのは、三角面化したほう(boat.obj)。boat_quad.obj は、Blender で直すときの元データ
	ObjModel* boatModel = ModelManager::LoadModel(GetAssetPath("Model/Boat/boat.obj"));
	ObjModel* fishModel = ModelManager::LoadModel(GetAssetPath("Model/Fish/fish.obj"));
	ObjModel* bubbleModel = ModelManager::LoadModel(GetAssetPath("Model/Bubble/bubble.obj"));

	InitializeStage();

	// ── プレイヤーとボス(1つずつ) ──
	player_.Initialize(boatModel);
	boss_.Initialize(fishModel);   // サメのモデルができるまでは、魚を大きくして代用する

	// ── 使い回すもの(ここで全部作っておき、ゲーム中は、作ったり壊したりしない) ──
	enemies_.Create(EnemyConfig::kPoolSize, fishModel);
	bubbles_.Create(EnemyConfig::kPoolSize, bubbleModel);                  // 敵1体につき、泡は1つまで。敵と同じ数があれば、足りなくならない
	bubbleProjectiles_.Create(BubbleShotConfig::kPoolSize, bubbleModel);
	needleProjectiles_.Create(NeedleConfig::kPoolSize, bubbleModel);       // 針のモデルができるまでは、泡の球を細長くして代用する
	explosions_.Create(EffectConfig::kExplosionPoolSize, bubbleModel);

	InitializeCamera();
}

void GamePlayScene::InitializeStage() {
	// ── 海面(エンジンの Water)。板のモデルを、寝かせて、大きく広げる ──
	water_.SetModel(ModelManager::LoadModel(GetEngineResourcePath("3D/plane.obj")));
	const float waterSize = FieldConfig::kWaterHalfSize;   // 板のモデルは ±1 の大きさなので、拡大率 = 中心から端までの長さ
	water_.transform.scale_ = { waterSize, waterSize, waterSize };
	water_.transform.rotation_.x = std::numbers::pi_v<float> / 2.0f;   // 立っている板を、90度倒して、水平にする
	water_.transform.translation_ = { 0.0f, 0.0f, 0.0f };              // 水面の高さは y = 0
	water_.params.color = ColorCodeToVector4(0x2060A0FF);              // 0xRRGGBBAA。水っぽい青
	// 法線マップ(波の模様)。色ではなく数値の画像なので、sRGBにしない(false)
	water_.SetNormalMap(static_cast<uint32_t>(
		Engine::LoadTexture(GetEngineResourcePath("2D/water_normal.png"), false)));
	// 平面反射(water_.EnableReflection())は、使っていない。
	// 見下ろしのカメラだと、反射はほとんど見えない(水の反射は、浅い角度で見たときに強くなる)のに、全部の物を2回描くことになるため。
	// カメラを低くして、水面に船を映したくなったら、ここで water_.EnableReflection(); を呼ぶ

	// ── 空。同じ画像を、水面への映り込み(環境マップ)にも使う ──
	const int skyTexture = Engine::LoadTexture(GetEngineResourcePath("2D/sky_sphere.png"));
	skysphere_.SetTexture(static_cast<uint32_t>(skyTexture));
	Engine::SetEnvironmentMap(skyTexture);
}

void GamePlayScene::InitializeCamera() {
	camera_.Initialize();
	// 見下ろす角度(X軸まわりに、プラスへ回すと、下を向く)。高さと、手前へ引いた長さから求める
	camera_.transform_.rotate = { std::atan2(CameraConfig::kHeight, CameraConfig::kBack), 0.0f, 0.0f };
	camera_.SetFarClip(CameraConfig::kFarClip);
	debugCamera_.Initialize();

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	// (Cameraは、デストラクタがCameraManagerへの登録を解除するので、Finalizeでの後始末はいらない)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());

	// 最初のフレームから、マウスで狙う計算ができるように、行列を作っておく
	UpdateCamera();
}

/*==================================================
　　　　　更新
===================================================*/

void GamePlayScene::Update() {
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
	else if (Input::IsKeyTrigger(DIK_R)) {
		// クリア・ゲームオーバーのあとは、Rキーで、最初からやり直す(同じシーンを、作り直す)
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}

	UpdateCamera();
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

	// ② 敵を出して、全部の物を動かす
	UpdateEnemySpawn(deltaTime);
	UpdateObjects(deltaTime);

	// ③ 動かした結果、当たっているものを調べる
	CheckCollisions();

	// ④ ボスの出現と、勝ち負けの判定
	UpdatePhase();
}

void GamePlayScene::UpdateAim() {
	// 今、画面を映しているカメラから見て、マウスカーソルが指している水面(y = 0)の点を求める
	const Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
	Vector3 point = { 0.0f, 0.0f, 0.0f };
	if (camera != nullptr && MouseAim::GetPointOnPlane(*camera, 0.0f, point)) {
		aimPoint_ = point;
	}
	// 求められなかったときは、前のフレームの点を、そのまま使う
}

void GamePlayScene::UpdateShooting() {
#ifdef USE_IMGUI
	// マウスが ImGui の窓の上にあるときは、撃たない(窓を操作するクリックで、弾が出ないように)
	if (ImGui::GetIO().WantCaptureMouse) {
		return;
	}
#endif

	// 泡弾: プレイヤーが「撃つ」と決めたら、空いている弾を1つ探して、撃つ
	if (player_.TryFireBubble()) {
		if (BubbleProjectile* shot = bubbleProjectiles_.FindInactive()) {
			shot->Fire(player_.GetMuzzlePosition(), player_.GetForward());
		}
	}

	// 針: 同じ(クールタイムは、Player::TryFireNeedle の中で管理している)
	if (player_.TryFireNeedle()) {
		if (NeedleProjectile* needle = needleProjectiles_.FindInactive()) {
			needle->Fire(player_.GetMuzzlePosition(), player_.GetForward());
		}
	}
}

void GamePlayScene::UpdateEnemySpawn(float deltaTime) {
	// 通常敵は、ボスが出たあとも、出し続ける。
	// ボスは泡で捕獲できず、爆発でしかダメージを与えられないので、ボスの近くで泡に閉じ込める魚が、必要になるため

	// 出現の間隔が来るまで、待つ
	GameUtil::CountDown(enemySpawnTimer_, deltaTime);
	if (enemySpawnTimer_ > 0.0f) {
		return;
	}
	enemySpawnTimer_ = EnemyConfig::kSpawnInterval;

	// 同時に出る数の上限に達していたら、出さない
	if (enemies_.CountActive() >= EnemyConfig::kMaxAlive) {
		return;
	}
	Enemy* enemy = enemies_.FindInactive();
	if (enemy == nullptr) {
		return;
	}

	// プレイヤーを中心にした円の上の、ランダムな位置(画面の外)に出す
	const float angle = Random::Range(0.0f, 2.0f * std::numbers::pi_v<float>);
	const Vector3 offset = { std::cos(angle) * EnemyConfig::kSpawnDistance, 0.0f, std::sin(angle) * EnemyConfig::kSpawnDistance };
	enemy->Spawn(player_.GetPosition() + offset);
}

void GamePlayScene::UpdateObjects(float deltaTime) {
	const Vector3& playerPosition = player_.GetPosition();

	for (const auto& enemy : enemies_) {
		enemy->Update(deltaTime, playerPosition);
	}
	boss_.Update(deltaTime, playerPosition);

	for (const auto& shot : bubbleProjectiles_) {
		shot->Update(deltaTime);
	}
	for (const auto& needle : needleProjectiles_) {
		needle->Update(deltaTime);
	}
	// 泡は、敵のあとに更新する(敵の、今のフレームの位置に合わせるため)
	for (const auto& bubble : bubbles_) {
		bubble->Update();
	}
	for (const auto& explosion : explosions_) {
		explosion->Update(deltaTime);
	}
}

void GamePlayScene::UpdatePhase() {
	// 通常敵を、決めた数だけ倒したら、ボスが出現する(1回だけ)
	if (!hasBossAppeared_ && killCount_ >= BossConfig::kAppearKillCount) {
		hasBossAppeared_ = true;
		// プレイヤーの奥(+Z)の、画面の外に出す
		const Vector3& playerPosition = player_.GetPosition();
		boss_.Appear({ playerPosition.x, 0.0f, playerPosition.z + BossConfig::kAppearDistance });
	}

	// ボスを倒したら、ゲームクリア
	if (boss_.IsDefeated()) {
		phase_ = Phase::GameClear;
	}
	// プレイヤーのHPが0になったら、ゲームオーバー
	if (player_.IsDead()) {
		phase_ = Phase::GameOver;
	}
}

void GamePlayScene::UpdateCamera() {
	if (isDebugCameraActive_) {
		debugCamera_.Update(); // デバッグカメラは、自分の定数バッファへ転送まで行う
		return;
	}

	// プレイヤーの、ななめ上・手前から見下ろす。プレイヤーについていくので、プレイヤーは、いつも画面の中央にいる
	const Vector3& playerPosition = player_.GetPosition();
	camera_.transform_.translate = {
		playerPosition.x,
		CameraConfig::kHeight,
		playerPosition.z - CameraConfig::kBack,
	};
	camera_.Update();
}

/*==================================================
　　　　　当たり判定
===================================================*/

void GamePlayScene::CheckCollisions() {
	// 当たり判定は、全部「球と球」。IsCollision は、エンジンの Collision の関数(引数の型から、自動で見つかる)

	// ── ① 泡弾 × 敵 → 敵を泡に閉じ込める ──
	for (const auto& shot : bubbleProjectiles_) {
		if (!shot->IsActive()) {
			continue;
		}

		// ボスは捕獲できない。当たった泡弾は、消えるだけ
		if (boss_.IsActive() && IsCollision(shot->GetCollider(), boss_.GetCollider())) {
			shot->Deactivate();
			continue;
		}

		for (const auto& enemy : enemies_) {
			// 出ていない敵と、もう捕獲されている敵は、対象外
			if (!enemy->IsActive() || enemy->IsCaptured()) {
				continue;
			}
			if (!IsCollision(shot->GetCollider(), enemy->GetCollider())) {
				continue;
			}

			// 空いている泡を1つ探して、この敵を閉じ込める(泡と敵の関連付けは、Bubble が持つ)
			if (Bubble* bubble = bubbles_.FindInactive()) {
				bubble->Capture(enemy.get());
			}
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
		for (const auto& bubble : bubbles_) {
			if (!bubble->IsActive() || !IsCollision(needle->GetCollider(), bubble->GetCollider())) {
				continue;
			}
			needle->Deactivate();
			ExplodeChain(bubble.get());
			break; // この針は消えたので、ほかの泡は調べない
		}
	}

	// ── ③ 敵 × プレイヤー → プレイヤーにダメージ ──
	// (捕獲中の敵は、攻撃できない。無敵時間は、Player::TakeDamage の中で見ている)
	for (const auto& enemy : enemies_) {
		if (!enemy->IsActive() || enemy->IsCaptured()) {
			continue;
		}
		if (IsCollision(enemy->GetCollider(), player_.GetCollider())) {
			player_.TakeDamage(EnemyConfig::kContactDamage);
		}
	}

	// ── ④ ボス × プレイヤー → プレイヤーにダメージ ──
	if (boss_.IsActive() && IsCollision(boss_.GetCollider(), player_.GetCollider())) {
		player_.TakeDamage(BossConfig::kContactDamage);
	}
}

/*==================================================
　　　　　泡の爆発と連鎖
===================================================*/

void GamePlayScene::ExplodeChain(Bubble* firstBubble) {
	// 爆発の中心を、起きる順番に並べた列。
	// 先頭から1つずつ爆発させ、その範囲にあった泡を破裂させて、中心を列の後ろに足していく。
	// 列を最後まで処理し終えたら、連鎖の終わり。
	//
	// 無限ループにならない理由: 泡は、列に足すときに Burst() で「破裂済み」(IsActive() == false)になる。
	// 破裂済みの泡は、もう巻き込まれないので、1つの泡が列に入るのは1回だけ。泡の数は決まっているので、必ず終わる。
	std::vector<Vector3> explosionCenters;
	explosionCenters.push_back(firstBubble->GetPosition());
	firstBubble->Burst();

	for (size_t i = 0; i < explosionCenters.size(); ++i) {
		// コピーで受け取る(下の push_back で、vector の中身が引っ越すことがあるので、参照では持たない)
		const Vector3 center = explosionCenters[i];

		// 何回目の爆発かで、ダメージが増える(1回目 = 1.0倍、2回目 = 1.5倍、…)
		const size_t chainCount = i + 1;
		const float damage = BubbleConfig::kExplosionDamage * GetChainMultiplier(chainCount);
		ApplyExplosionDamage(center, damage);

		// 爆発の演出(空きがなければ、演出だけ省く)
		if (Explosion* explosion = explosions_.FindInactive()) {
			explosion->Start(center, BubbleConfig::kExplosionRadius);
		}

		// 爆発の範囲にある、ほかの泡を巻き込む(連鎖)
		const Collision::Sphere explosionArea = GameUtil::MakeCollider(center, BubbleConfig::kExplosionRadius);
		for (const auto& bubble : bubbles_) {
			if (bubble->IsActive() && IsCollision(explosionArea, bubble->GetCollider())) {
				explosionCenters.push_back(bubble->GetPosition());
				bubble->Burst();
			}
		}
	}

	// 連鎖の終わり。連鎖数は、この関数の中だけの値(列の長さ)なので、次の爆発では、また1回目から数える
	lastChainCount_ = static_cast<int>(explosionCenters.size());

	// 泡が巻き込まれないまま、中の敵だけが倒された場合に備えて、空になった泡を消す
	RemoveEmptyBubbles();
}

void GamePlayScene::ApplyExplosionDamage(const Vector3& center, float damage) {
	const Collision::Sphere explosionArea = GameUtil::MakeCollider(center, BubbleConfig::kExplosionRadius);

	// 範囲の中の通常敵(捕獲中でも、泳いでいても、ダメージを受ける)
	for (const auto& enemy : enemies_) {
		if (!enemy->IsActive() || !IsCollision(explosionArea, enemy->GetCollider())) {
			continue;
		}
		// TakeDamage は、倒したときに true を返す
		if (enemy->TakeDamage(damage)) {
			++killCount_;
		}
	}

	// 範囲の中のボス(ボスにダメージを与える方法は、この爆発だけ)
	if (boss_.IsActive() && IsCollision(explosionArea, boss_.GetCollider())) {
		boss_.TakeDamage(damage);
	}
}

void GamePlayScene::RemoveEmptyBubbles() {
	for (const auto& bubble : bubbles_) {
		if (bubble->IsActive() && !bubble->IsEnemyAlive()) {
			bubble->Burst(); // 中の敵は、もういないので、泡が消えるだけ
		}
	}
}

/*==================================================
　　　　　描画
===================================================*/

void GamePlayScene::Draw() {
	// モデル(Object3D)・水・空は、エンジンが自動で描くので、ここで描くものはない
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

	for (const auto& enemy : enemies_) {
		if (enemy->IsActive()) {
			Collision::DrawDebug(enemy->GetCollider(), 0xFF0000FF);   // 敵: 赤
		}
	}
	if (boss_.IsActive()) {
		Collision::DrawDebug(boss_.GetCollider(), 0xFF00FFFF);   // ボス: 紫
	}
	for (const auto& bubble : bubbles_) {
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
		ImGui::Text("Phase: GAME CLEAR  (R: restart)");
		break;
	case Phase::GameOver:
		ImGui::Text("Phase: GAME OVER  (R: restart)");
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
	}
	ImGui::Text("Last chain: %d", lastChainCount_);

	// ── 操作説明 ──
	ImGui::Separator();
	ImGui::Text("WASD / Arrows : Move");
	ImGui::Text("Mouse         : Aim");
	ImGui::Text("Left click    : Bubble shot (hold)");
	ImGui::Text("Right click   : Needle (pops a bubble)");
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

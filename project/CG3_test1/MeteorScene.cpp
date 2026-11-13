#include "MeteorScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void MeteorScene::Initialize() {
	auto* particleManager = ParticleManager::GetInstance();

	// このシーン専用の保存ファイル(シーンごとに分ける)
	particleManager->settingsFilePath = "Data/meteor_particles.json";

	// 粒のグループは、効果の種類ごとに1つ(隕石が何体いても、描画はグループごとに1回)。
	// 画像は、どれも circle.png(黒地に白い丸)。Add(足し算)で描くので、黒い部分は何も足されず、丸だけが光る
	const std::string circleTexture = GetEngineResourcePath("2D/circle.png");
	particleManager->CreateParticleGroup(Meteorite::kTrailGroupName, circleTexture);
	particleManager->CreateParticleGroup(Meteorite::kSplashDropGroupName, circleTexture, 1024);   // 着地のときだけ出るので、上限は小さめ
	particleManager->CreateParticleGroup(Meteorite::kSplashMistGroupName, circleTexture, 1024);

	// ── 以下、見た目の初期値(保存ファイルがないときは、これで始まる)──

	// 軌跡: オレンジに光って、赤くなりながら、小さく消える
	ParticleManager::ParticleGroupSettings& trail = particleManager->GetSettings(Meteorite::kTrailGroupName);
	trail.spawnRange = { 0.2f, 0.2f, 0.2f };
	trail.velocityMin = { -0.3f, -0.3f, -0.3f };
	trail.velocityMax = { 0.3f, 0.3f, 0.3f };
	trail.lifeTimeMin = 0.4f;
	trail.lifeTimeMax = 0.7f;
	trail.randomRotateZ = true;
	trail.startSize = 0.8f;
	trail.endSize = 0.1f;
	trail.useRandomColor = false;
	trail.startColor = { 1.0f, 0.7f, 0.3f, 1.0f };
	trail.endColor = { 1.0f, 0.2f, 0.05f, 0.0f };
	trail.blendMode = kBlendModeAdd;   // 重なるほど明るくなる(発光)

	// 水しぶきの水滴: 上へ飛び出し、円形に広がって、重力で弧を描いて落ちる
	ParticleManager::ParticleGroupSettings& drop = particleManager->GetSettings(Meteorite::kSplashDropGroupName);
	drop.spawnRange = { 0.3f, 0.0f, 0.3f };
	drop.useRadialVelocity = true;      // 横は、角度ランダム × 速さ(上から見て円形)
	drop.radialSpeedMin = 1.5f;
	drop.radialSpeedMax = 4.5f;
	drop.velocityMin = { 0.0f, 6.0f, 0.0f };    // 縦(上向き)の速さ。radial のときは y だけ使う
	drop.velocityMax = { 0.0f, 11.0f, 0.0f };
	drop.gravity = { 0.0f, -25.0f, 0.0f };      // 上向きの速さが減り、やがて落ちてくる
	drop.lifeTimeMin = 0.7f;
	drop.lifeTimeMax = 1.0f;
	drop.randomRotateZ = true;
	drop.startSize = 0.35f;
	drop.endSize = 0.15f;
	drop.useRandomColor = false;
	drop.startColor = { 0.85f, 0.95f, 1.0f, 1.0f };
	drop.endColor = { 0.5f, 0.75f, 1.0f, 0.0f };
	drop.blendMode = kBlendModeAdd;

	// 水しぶきの霧: 着地点で、ゆっくり広がりながら大きくなって消える
	ParticleManager::ParticleGroupSettings& mist = particleManager->GetSettings(Meteorite::kSplashMistGroupName);
	mist.spawnRange = { 0.5f, 0.1f, 0.5f };
	mist.useRadialVelocity = true;
	mist.radialSpeedMin = 0.5f;
	mist.radialSpeedMax = 1.5f;
	mist.velocityMin = { 0.0f, 0.5f, 0.0f };
	mist.velocityMax = { 0.0f, 2.0f, 0.0f };
	mist.gravity = { 0.0f, 0.0f, 0.0f };
	mist.lifeTimeMin = 0.5f;
	mist.lifeTimeMax = 0.8f;
	mist.randomRotateZ = true;
	mist.startSize = 1.0f;
	mist.endSize = 2.5f;
	mist.useRandomColor = false;
	mist.startColor = { 0.8f, 0.9f, 1.0f, 0.6f };
	mist.endColor = { 0.8f, 0.9f, 1.0f, 0.0f };
	mist.blendMode = kBlendModeAdd;

	// 前に保存した設計図があれば、読み込む(グループを作ったあとに呼ぶ)
	particleManager->LoadSettings(particleManager->settingsFilePath);

	// 隕石(球のモデル。軽い = ポリゴンが少ない)
	meteoriteManager_.Initialize(ModelManager::LoadModel(GetEngineResourcePath("3D/sphere.obj")));

	// 空(既存の画像)。同じ画像を、環境マップ(水への空の映り込み)にも使う
	const int skyTexture = Engine::LoadTexture(GetEngineResourcePath("2D/sky_sphere.png"));
	skysphere_.SetTexture(static_cast<uint32_t>(skyTexture));
	Engine::SetEnvironmentMap(skyTexture);

	// 水面(y = 0)。plane.obj は -1〜+1 の板なので、scale がそのまま「中心から端までの長さ」になる
	water_.SetModel(ModelManager::LoadModel(GetEngineResourcePath("3D/plane.obj")));
	water_.transform.rotation_ = { 1.5707963f, 0.0f, 0.0f };   // 板を寝かせる(固定)
	water_.transform.translation_ = { 0.0f, 0.0f, 0.0f };      // y = 0(固定)
	water_.transform.scale_ = { 30.0f, 30.0f, 1.0f };          // 寝かせたので、x = 横(X)、y = 奥行き(Z)。z は厚み(板なので効かない)
	water_.params.color = ColorCodeToVector4(0x2060A0FF);      // 0xRRGGBBAA。水っぽい青
	water_.params.reflectivity = 0.04f;                        // 水の F0
	water_.SetNormalMap(static_cast<uint32_t>(Engine::LoadTexture(GetEngineResourcePath("2D/water_normal.png"), false)));   // 波の模様(既存の画像)
	water_.EnableReflection();   // 平面反射(隕石・軌跡・水しぶきが、水面に映る)

	// カメラ: 水の手前・上から、見下ろす
	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.33f,0.0f,0.0f },{ 0.0f,28.0f,-80.0f } };
	camera_.SetFarClip(farClip_);   // 遠くまで描く(初期値100では、奥の隕石が途中から急に現れる)
	debugCamera_.Initialize();
	debugCamera_.GetCamera().SetFarClip(farClip_);   // デバッグカメラも同じにする

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());
}

void MeteorScene::Finalize() {
	// Initializeで作ったグループを片付ける(再び入ったとき、同じ名前で作れるようにする)
	auto* particleManager = ParticleManager::GetInstance();
	particleManager->RemoveParticleGroup(Meteorite::kTrailGroupName);
	particleManager->RemoveParticleGroup(Meteorite::kSplashDropGroupName);
	particleManager->RemoveParticleGroup(Meteorite::kSplashMistGroupName);
}

void MeteorScene::Update() {
#ifdef USE_IMGUI
	// デバッグカメラ(Spaceで切り替え)
	if (Input::IsKeyTrigger(DIK_SPACE)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
		CameraManager::GetInstance()->SetActiveCamera(isDebugCameraActive_ ? "debug" : "main");
	}
#endif

	if (isDebugCameraActive_) {
		debugCamera_.Update();   // デバッグカメラは、自分の定数バッファへ転送まで行う
	}
	else {
		camera_.Update();
	}

	// 水の大きさを、隕石の管理クラスに渡す(着地範囲 = 水の大きさ − 端の余白。ImGuiで水を拡大すると、すぐ広がる)
	meteoriteManager_.SetGroundHalfSize({ water_.transform.scale_.x, water_.transform.scale_.y });

	// 隕石を出して、動かす(スロー演出などにも連動するよう、timeScale 込みの時間を使う)
	meteoriteManager_.Update(TimeManager::GetDeltaTime());

	// 水の行列と見た目を、GPUへ送る
	water_.Update();

#ifdef USE_IMGUI
	if (showLandingArea_) {
		DrawLandingArea();
	}
	DrawImGui();
#endif
}

void MeteorScene::Draw() {
	// 隕石(Object3D)と粒は、エンジン(RenderSystem)が、自動で描く
}

#ifdef USE_IMGUI
void MeteorScene::DrawLandingArea() {
	// 水面のすぐ上に、着地範囲(±X, ±Z)の四角を描く(y = 0 ちょうどだと、水面と重なって見えにくい)
	const Vector2 range = meteoriteManager_.GetLandingRange();
	constexpr float kLineHeight = 0.05f;
	const Vector3 corners[4] = {
		{ -range.x, kLineHeight, -range.y },
		{  range.x, kLineHeight, -range.y },
		{  range.x, kLineHeight,  range.y },
		{ -range.x, kLineHeight,  range.y },
	};
	for (int i = 0; i < 4; ++i) {
		LineDrawer::GetInstance()->AddLine(corners[i], corners[(i + 1) % 4], 0xFFFF00FF);   // 黄色(0xRRGGBBAA)
	}
}

void MeteorScene::DrawImGui() {
	ImGui::Begin("Meteor");

	ImGui::Text("FPS (average): %.1f", ImGui::GetIO().Framerate);

	if (ImGui::CollapsingHeader("Camera")) {
		ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
		ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.1f, -500.0f, 500.0f);
		ImGui::DragFloat3("CameraRotate", &camera_.transform_.rotate.x, 0.01f, -3.14f, 3.14f);
		if (ImGui::DragFloat("Far Clip", &farClip_, 1.0f, 10.0f, 10000.0f)) {
			camera_.SetFarClip(farClip_);
			debugCamera_.GetCamera().SetFarClip(farClip_);
		}
	}

	ImGui::Checkbox("Show Landing Area", &showLandingArea_);

	// 水の大きさと見た目
	DrawWaterImGui();

	// 隕石の出し方(角度・速さ・数・色など)
	meteoriteManager_.DrawImGui();

	// 軌跡の設計図と、粒の数(Alive)、Save / Load ボタン
	ParticleManager::GetInstance()->DrawImGui();

	ImGui::End();
}

void MeteorScene::DrawWaterImGui() {
	// エンジンの Water::DrawImGui は、位置と回転も変えられるので使わない(反射の平面は、水の高さ・水平が前提)
	if (!ImGui::CollapsingHeader("Water", ImGuiTreeNodeFlags_DefaultOpen)) {
		return;
	}
	// 大きさ(中心から端まで)。寝かせた板なので、scale の x = 横(X)、y = 奥行き(Z)
	ImGui::DragFloat2("Size (+-X, +-Z)", &water_.transform.scale_.x, 0.1f, 1.0f, 500.0f);

	// 見た目(WaterParams の全項目)
	WaterParams& params = water_.params;
	ImGui::ColorEdit4("Water Color", &params.color.x);
	ImGui::SliderFloat("Reflectivity (F0)", &params.reflectivity, 0.0f, 1.0f);
	ImGui::SliderFloat("Normal Strength", &params.normalStrength, 0.0f, 1.0f);
	ImGui::DragFloat("Tiling", &params.tiling, 0.001f, 0.001f, 2.0f);
	ImGui::DragFloat("Flow Speed", &params.flowSpeed, 0.001f, 0.0f, 0.5f);
	ImGui::DragFloat("Reflection Distortion", &params.reflectionDistortion, 0.001f, 0.0f, 0.3f);
}
#endif

#include "MeteorScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void MeteorScene::Initialize() {
	auto* particleManager = ParticleManager::GetInstance();

	// このシーン専用の保存ファイル(シーンごとに分ける)
	particleManager->settingsFilePath = "Data/meteor_particles.json";

	// 軌跡のグループ(隕石が何体いても、グループは1つ = 描画は1回)
	particleManager->CreateParticleGroup(kTrailGroupName, GetEngineResourcePath("2D/circle.png"));

	// 軌跡の見た目の初期値(ファイルがないときは、これで始まる): オレンジに光って、赤くなりながら、小さく消える
	ParticleManager::ParticleGroupSettings& trail = particleManager->GetSettings(kTrailGroupName);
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

	// 前に保存した設計図があれば、読み込む(グループを作ったあとに呼ぶ)
	particleManager->LoadSettings(particleManager->settingsFilePath);

	// 隕石(球のモデル。軽い = ポリゴンが少ない)
	meteoriteManager_.Initialize(ModelManager::LoadModel(GetEngineResourcePath("3D/sphere.obj")), kTrailGroupName);

	// カメラ: 着地範囲の手前・少し上から、見下ろす
	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.3f,0.0f,0.0f },{ 0.0f,18.0f,-65.0f } };
	camera_.SetFarClip(farClip_);   // 遠くまで描く(初期値100では、奥の隕石が途中から急に現れる)
	debugCamera_.Initialize();
	debugCamera_.GetCamera().SetFarClip(farClip_);   // デバッグカメラも同じにする

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());
}

void MeteorScene::Finalize() {
	// Initializeで作ったグループを片付ける(再び入ったとき、同じ名前で作れるようにする)
	ParticleManager::GetInstance()->RemoveParticleGroup(kTrailGroupName);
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

	// 隕石を出して、動かす(スロー演出などにも連動するよう、timeScale 込みの時間を使う)
	meteoriteManager_.Update(TimeManager::GetDeltaTime());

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
	// y = 0 の面に、着地範囲(±X, ±Z)の四角を描く
	const Vector2& range = meteoriteManager_.settings.landingRange;
	const Vector3 corners[4] = {
		{ -range.x, 0.0f, -range.y },
		{  range.x, 0.0f, -range.y },
		{  range.x, 0.0f,  range.y },
		{ -range.x, 0.0f,  range.y },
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

	// 隕石の出し方(角度・速さ・数・色など)
	meteoriteManager_.DrawImGui();

	// 軌跡の設計図と、粒の数(Alive)、Save / Load ボタン
	ParticleManager::GetInstance()->DrawImGui();

	ImGui::End();
}
#endif

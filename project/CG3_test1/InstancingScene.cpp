#include "InstancingScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void InstancingScene::Initialize() {
	auto* particleManager = ParticleManager::GetInstance();

	// このシーン専用の保存ファイル(シーンごとに分ける)
	particleManager->settingsFilePath = "Data/instancing_particles.json";

	// 同時に置ける最大数は、100。表示するのは10個だけ
	particleManager->CreateParticleGroup(kGroupName, GetEngineResourcePath("2D/uvChecker.png"), 100);

	// 「動かず、消えず、色も変わらない板」にする(ファイルがないときは、これで始まる)
	ParticleManager::ParticleGroupSettings& settings = particleManager->GetSettings(kGroupName);
	settings.spawnRange = { 0.0f, 0.0f, 0.0f };
	settings.velocityMin = { 0.0f, 0.0f, 0.0f };
	settings.velocityMax = { 0.0f, 0.0f, 0.0f };
	settings.lifeTimeMin = 100000.0f;   // 十分長い寿命(約28時間)。実質、消えない
	settings.lifeTimeMax = 100000.0f;
	settings.randomRotateZ = false;   // 板を傾けない(きれいに重ねる)
	settings.startSize = kQuadSize;
	settings.endSize = kQuadSize;
	settings.useRandomColor = false;
	settings.startColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	settings.endColor = { 1.0f, 1.0f, 1.0f, 1.0f };   // アルファも同じ = 透明にならない
	settings.blendMode = kBlendModeNormal;

	// 前に保存した設計図があれば、読み込む(グループを作ったあとに呼ぶ)
	particleManager->LoadSettings(particleManager->settingsFilePath);

	// 板が、カメラのほうを向かないようにする(マネージャー全体の設定。Finalizeで元に戻す)
	particleManager->useBillboard_ = false;

	// 10個を、等間隔にずらして置く。粒は深度を書かないので、あとから置いた板が上に重なる
	// → 奥の板から、先に置く(いちばん手前の板が、最後 = 一番上になる)
	for (uint32_t k = kQuadCount; k-- > 0;) {   // k = 9, 8, ... 0(0がいちばん手前)
		const float step = static_cast<float>(k);
		const Vector3 position = { kQuadStart.x + kQuadStep.x * step, kQuadStart.y + kQuadStep.y * step, kQuadStart.z + kQuadStep.z * step };
		particleManager->Emit(kGroupName, position, 1);
	}

	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	debugCamera_.Initialize();

	// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
	CameraManager::GetInstance()->Register("main", &camera_);
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());
}

void InstancingScene::Finalize() {
	auto* particleManager = ParticleManager::GetInstance();
	// Initializeで作ったグループを片付ける(再び入ったとき、同じ名前で作れるようにする)
	particleManager->RemoveParticleGroup(kGroupName);
	// 変えた、マネージャー全体の設定を、元に戻す(次のシーンに持ち越さない)
	particleManager->useBillboard_ = true;
}

void InstancingScene::Update() {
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

#ifdef USE_IMGUI
	DrawImGui();
#endif
}

void InstancingScene::Draw() {
	// 粒は、エンジン(RenderSystem)が、自動で描く
}

#ifdef USE_IMGUI
void InstancingScene::DrawImGui() {
	ImGui::Begin("Instancing");

	ImGui::Text("FPS (average): %.1f", ImGui::GetIO().Framerate);
	ImGui::Text("Quads: %u (1 group, 1 DrawInstanced)", kQuadCount);

	if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
		ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.01f, -100.0f, 100.0f);
	}

	// グループの設計図と、粒の数(Alive)、Save / Load ボタン
	ParticleManager::GetInstance()->DrawImGui();

	ImGui::End();
}
#endif

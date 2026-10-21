#include<Windows.h>
#include<Engine.h>
#include <memory>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

// このアプリ(ゲーム側)の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
// メンバのunique_ptrなどは、Engine::Finalizeより前に自動で解放される。
class MyGame : public Game {
public:
	// 最初に1回だけ: 読み込みと生成
	void Start() override {
	//	int circle = Engine::LoadTexture(GetEngineResourcePath("2D/circle.png"));
	  
		
		auto* particleManager = ParticleManager::GetInstance();
		particleManager->CreateParticleGroup("circle", GetEngineResourcePath("2D/circle.png"));
		particleManager->CreateParticleGroup("ball", GetEngineResourcePath("2D/monsterBall.png"));

		camera_.Initialize();
		camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
		debugCamera_.Initialize();

		// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
		// ModelBatcher・LineDrawerは、描くときにアクティブカメラを、自分でもらう
		CameraManager::GetInstance()->Register("main", &camera_);
		CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());

		// サウンドの読み込み(ゲーム開始前に済ませておく。読み込みは重い処理なので、ゲーム中には呼ばない)
		seHandle_ = Engine::LoadSound(GetEngineResourcePath("sanpo.wav"));                  // wavファイル
		bgmHandle_ = Engine::LoadSound(GetEngineResourcePath("maou_14_shining_star.mp3"));  // mp3ファイル
	}

	// 毎フレーム: 更新
	void Update() override {

		const float deltaTime = TimeManager::GetUnscaledDeltaTime();

		/*==================================
		　　　　　更新処理
		===================================*/
		
		circleEmitter_.Update(deltaTime);
		ballEmitter_.Update(deltaTime);

		// サウンドの動作確認(キーで操作する)
		//   1:wavを再生  2:wavを停止  3:wavを一時停止  4:wavを再開  5:mp3をループ再生  6:mp3を停止
		if (Input::IsKeyTrigger(DIK_1)) { Engine::PlayAudio(seHandle_, false, soundVolume_); }
		if (Input::IsKeyTrigger(DIK_2)) { Engine::StopAudio(seHandle_); }
		if (Input::IsKeyTrigger(DIK_3)) { Engine::PauseAudio(seHandle_); }
		if (Input::IsKeyTrigger(DIK_4)) { Engine::ResumeAudio(seHandle_); }
		if (Input::IsKeyTrigger(DIK_5)) { Engine::PlayAudio(bgmHandle_, true, soundVolume_); }
		if (Input::IsKeyTrigger(DIK_6)) { Engine::StopAudio(bgmHandle_); }

#ifdef USE_IMGUI
		//デバックカメラ
		if (Input::IsKeyTrigger(DIK_SPACE)) {
			isDebugCameraActive_ = !isDebugCameraActive_;
			// 描画に使うカメラを切り替える
			CameraManager::GetInstance()->SetActiveCamera(isDebugCameraActive_ ? "debug" : "main");
		}
#endif

		if (isDebugCameraActive_) {
			debugCamera_.Update(); // デバッグカメラは、自分の定数バッファへ転送まで行う
		}
		else {
			camera_.Update(); // ImGuiで直接camera.transform_をいじる
		}

		//ライト
		Engine::SetDirectionalLight(lightColor_, Normalize(lightDirection_), lightIntensity_);

#ifdef USE_IMGUI
		DrawImGui();
#endif
	}

	// 毎フレーム: 描画の登録
	void Draw() override {
		/*==================================
		　　　　　描画処理
		===================================*/
		auto* particleManager = ParticleManager::GetInstance();
		if (particleManager->useField_) {
			Collision::DrawDebug(particleManager->accelerationField_.area, 0xffff00ff);
		}


	}

private:

	

#ifdef USE_IMGUI
	void DrawImGui() {
		// ── メインウィンドウ(カメラ・ライト・表示ON/OFF一覧) ──
		ImGui::Begin("Scene Control_Engine");

		//FPS
		if (ImGui::CollapsingHeader("Time", ImGuiTreeNodeFlags_DefaultOpen)) {
			// ImGuiが数フレーム分で平均したFPS(60付近で安定していればOK)
			ImGui::Text("FPS (average): %.1f", ImGui::GetIO().Framerate);
			// TimeManagerが測った直近1フレームのFPSとdeltaTime
			ImGui::Text("FPS (this frame): %.1f", 1.0f / TimeManager::GetUnscaledDeltaTime());
			ImGui::Text("DeltaTime: %.3f ms", TimeManager::GetUnscaledDeltaTime() * 1000.0f);
		}

		//カメラ
		if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
			ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.01f, -100.0f, 100.0f);
			ImGui::SliderAngle("CameraRotateX", &camera_.transform_.rotate.x);
			ImGui::SliderAngle("CameraRotateY", &camera_.transform_.rotate.y);
			ImGui::SliderAngle("CameraRotateZ", &camera_.transform_.rotate.z);
		}

		//ライト系
		if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::ColorEdit4("LightColor", &lightColor_.x);
			ImGui::DragFloat3("LightDirection", &lightDirection_.x, 0.01f, -1.0f, 1.0f);
			ImGui::SliderFloat("Intensity", &lightIntensity_, 0.0f, 10.0f);
		}
		
		//サウンド(操作はキー。音量は、次に鳴らすときから効く)
		if (ImGui::CollapsingHeader("Sound", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Text("1:wav Play  2:wav Stop  3:wav Pause  4:wav Resume");
			ImGui::Text("5:mp3 Play (loop)  6:mp3 Stop");
			ImGui::SliderFloat("Volume", &soundVolume_, 0.0f, 1.0f);
		}

		//パーテイクル系
		auto* particleManager = ParticleManager::GetInstance();
		ImGui::Checkbox("particleBillboard", &particleManager->useBillboard_);

		DrawEmitterImGui("circle Emitter", circleEmitter_);
		DrawEmitterImGui("ball Emitter", ballEmitter_);

		ImGui::Checkbox("useField", &particleManager->useField_);
		ImGui::DragFloat3("FieldAcceleration", &particleManager->accelerationField_.acceleration.x, 0.1f, -100.0f, 100.0f);
		ImGui::DragFloat3("FieldAreaMin", &particleManager->accelerationField_.area.min.x, 0.01f);
		ImGui::DragFloat3("FieldAreaMax", &particleManager->accelerationField_.area.max.x, 0.01f);
		


		if (ImGui::CollapsingHeader("BlendMode", ImGuiTreeNodeFlags_DefaultOpen)) {
			if (ImGui::Combo("3D BlendMode", &blendMode3DIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode3D(static_cast<BlendMode>(blendMode3DIndex_));
			}
			if (ImGui::Combo("2D BlendMode", &blendMode2DIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode2D(static_cast<BlendMode>(blendMode2DIndex_));
			}
			if (ImGui::Combo("Particle BlendMode", &blendModeParticleIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendModeParticle(static_cast<BlendMode>(blendModeParticleIndex_));
			}
		}

		ImGui::End();
	}


	static void DrawEmitterImGui(const char* label, ParticleEmitter& emitter) {
		ImGui::PushID(label);   // 同じ名前の項目が2つ並んでも、ImGuiが区別できるようにする
		ImGui::Text("%s", label);
		if (ImGui::Button("Emit Now")) {
			emitter.Emit();
		}
		ImGui::DragFloat3("Translate", &emitter.transform.translate.x, 0.01f, -100.0f, 100.0f);
		ImGui::DragFloat("Frequency", &emitter.frequency, 0.01f, 0.0f, 10.0f);
		int count = static_cast<int>(emitter.count);
		if (ImGui::DragInt("Count", &count, 0.1f, 0, 100)) {
			emitter.count = static_cast<uint32_t>(count);
		}
		ImGui::PopID();
	}
	
#endif

	/*==========
	変数の宣言
	===========*/

	

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity_ = 1.0f;

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;

	// サウンド(Engine::LoadSoundでもらったハンドル)
	int seHandle_ = -1;     // 効果音の確認用(wav)
	int bgmHandle_ = -1;    // BGMの確認用(mp3)
	float soundVolume_ = 0.3f;  // 確認用の音量(いきなり大きな音が鳴らないように、小さめにしておく)

	int blendMode3DIndex_ = kBlendModeNormal;
	int blendMode2DIndex_ = kBlendModeNormal;
	int blendModeParticleIndex_ = kBlendModeNormal;

	static constexpr const char* kBlendModeNames[] = {
	  "None",
	  "Normal",
	  "Add",
	  "Subtract",
	  "Multiply",
	  "Screen",
	};

	ParticleEmitter circleEmitter_{ "circle", Transform{ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ -3.0f,0.0f,0.0f } }, 3, 0.5f };
	ParticleEmitter ballEmitter_{ "ball",   Transform{ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 3.0f,0.0f,0.0f } }, 3, 0.5f };

};


//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<MyGame>(L"CG2");

	return 0;
}

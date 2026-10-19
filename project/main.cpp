#include<Windows.h>
#include<Engine.h>
#include <memory>
#include <imgui/imgui.h>


// このアプリ(ゲーム側)の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
// メンバのunique_ptrなどは、Engine::Finalizeより前に自動で解放される。
//
// 動作確認の内容:
//   1. Object3D(自動登録・自動描画・半透明)
//   2. 親子関係(左: 親の回転に、腕 → 手がついてくる。切り離し・親の破棄も試せる)
//   3. 当たり判定(下: 動かせる図形と、4つの的との判定。当たると枠が赤くなる)
class MyGame : public Game {
public:
	// 最初に1回だけ: 読み込みと生成
	void Start() override {
		int circle = Engine::LoadTexture(GetEngineResourcePath("2D/circle.png"));
		particleTexture_ = circle;           // 追加
		
		
		camera_.Initialize();
		camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
		debugCamera_.Initialize();

		// 使うカメラを、名前を付けて登録する(最初に登録した"main"が、アクティブになる)
		// ModelBatcher・LineDrawerは、描くときにアクティブカメラを、自分でもらう
		CameraManager::GetInstance()->Register("main", &camera_);
		CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());

		particleSystem_.Initialize();

	}

	// 毎フレーム: 更新
	void Update() override {

		const float deltaTime = TimeManager::GetUnscaledDeltaTime();

		/*==================================
		　　　　　更新処理
		===================================*/
		

		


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

		// パーティクルは、今アクティブなカメラを基準にする(ビルボード用)
		particleSystem_.Update(deltaTime, *CameraManager::GetInstance()->GetActiveCamera());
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
		// パーティクルも、今アクティブなカメラで描く(camera_を直接渡すと、切り替えても見え方が変わらない)
		particleSystem_.Draw(*CameraManager::GetInstance()->GetActiveCamera(), particleTexture_);

		// Fieldの範囲を、黄色い線で表示(毎フレーム呼ぶ。描かれるのはEndFrame)
		if (particleSystem_.useField_) {
			Collision::DrawDebug(particleSystem_.accelerationField_.area, 0xffff00ff);
		}

	}

private:

	

#ifdef USE_IMGUI
	void DrawImGui() {
		// ── メインウィンドウ(カメラ・ライト・表示ON/OFF一覧) ──
		ImGui::Begin("Scene Control_Engine");


		if (ImGui::CollapsingHeader("Time", ImGuiTreeNodeFlags_DefaultOpen)) {
			// ImGuiが数フレーム分で平均したFPS(60付近で安定していればOK)
			ImGui::Text("FPS (average): %.1f", ImGui::GetIO().Framerate);
			// TimeManagerが測った直近1フレームのFPSとdeltaTime
			ImGui::Text("FPS (this frame): %.1f", 1.0f / TimeManager::GetUnscaledDeltaTime());
			ImGui::Text("DeltaTime: %.3f ms", TimeManager::GetUnscaledDeltaTime() * 1000.0f);
		}

		if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
			ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.01f, -100.0f, 100.0f);
			ImGui::SliderAngle("CameraRotateX", &camera_.transform_.rotate.x);
			ImGui::SliderAngle("CameraRotateY", &camera_.transform_.rotate.y);
			ImGui::SliderAngle("CameraRotateZ", &camera_.transform_.rotate.z);
		}

		if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::ColorEdit4("LightColor", &lightColor_.x);
			ImGui::DragFloat3("LightDirection", &lightDirection_.x, 0.01f, -1.0f, 1.0f);
			ImGui::SliderFloat("Intensity", &lightIntensity_, 0.0f, 10.0f);
		}
		
		ImGui::Checkbox("particleBillboard", &particleSystem_.useBillboard_);

		// 発生装置(Emitter)
		if (ImGui::Button("Add Particle")) {
			particleSystem_.EmitNow();
		}
		ImGui::DragFloat3("EmitterTranslate", &particleSystem_.emitter_.transform.translate.x, 0.01f, -100.0f, 100.0f);
		ImGui::DragFloat("EmitterFrequency", &particleSystem_.emitter_.frequency, 0.01f, 0.0f, 10.0f);
		int emitterCount = static_cast<int>(particleSystem_.emitter_.count);
		if (ImGui::DragInt("EmitterCount", &emitterCount, 0.1f, 0, 100)) {
			particleSystem_.emitter_.count = static_cast<uint32_t>(emitterCount);
		}
		// 加速度の場(Field)
		ImGui::Checkbox("useField", &particleSystem_.useField_);
		ImGui::DragFloat3("FieldAcceleration", &particleSystem_.accelerationField_.acceleration.x, 0.1f, -100.0f, 100.0f);
		ImGui::DragFloat3("FieldAreaMin", &particleSystem_.accelerationField_.area.min.x, 0.01f);
		ImGui::DragFloat3("FieldAreaMax", &particleSystem_.accelerationField_.area.max.x, 0.01f);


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

	ParticleSystem particleSystem_;
	int particleTexture_ = -1;
};


//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<MyGame>(L"CG2");

	return 0;
}

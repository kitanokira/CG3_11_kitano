#include<Windows.h>
#include<Engine.h>
#include <memory>
#include <imgui/imgui.h>


// このアプリ(ゲーム側)の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
// メンバのunique_ptrなどは、Engine::Finalizeより前に自動で解放される。
class MyGame : public Game {
public:
	// 最初に1回だけ: 読み込みと生成
	void Start() override {
		int uvChecker = Engine::LoadTexture(GetEngineResourcePath("2D/uvChecker.png"));

		sprite_.reset(Sprite::Create(uvChecker, { 125, 125 }));

		//バニー
		// モデルの持ち主はModelManager(同じパスなら、読み直さずに同じモデルが返る)
		fanceModel_ = ModelManager::LoadModel(GetEngineResourcePath("3D/suzanne.obj"));
		fanceTransform_.Initialize();

		// ── Object3D(作るだけで自動で描かれる)のテスト用 ──
		// Materialなし → モデル自身のMaterialで描かれる(不透明)
		testObject_ = std::make_unique<Object3D>(fanceModel_);
		testObject_->transform.translation_ = { -3.0f, 0.0f, 0.0f };

		// 固有Materialあり → αを変えるだけで、自動で半透明になる
		fadeObject_ = std::make_unique<Object3D>(fanceModel_);
		fadeObject_->transform.translation_ = { 3.0f, 0.0f, 0.0f };
		fadeObject_->CreateOwnMaterial().SetColor({ 1.0f, 0.5f, 0.5f, 1.0f });

		// ── バッチ描画(インスタンシング)のテスト用 ──
		batchTransforms_ = std::make_unique<WorldTransform[]>(kBatchMax);
		batchMaterials_ = std::make_unique<Material[]>(kBatchMax);
		for (int i = 0; i < kBatchMax; ++i) {
			batchTransforms_[i].Initialize();
			// 30列の格子状に並べる
			batchTransforms_[i].translation_ = {
				static_cast<float>(i % 30 - 15) * 2.5f,
				static_cast<float>(i / 30) * 2.5f,
				5.0f };

			batchMaterials_[i].Initialize();
			// インスタンスごとに色を変える(赤から緑へ)
			const float t = static_cast<float>(i) / kBatchMax;
			batchMaterials_[i].SetColor({ 1.0f - t, t, 0.5f, 1.0f });
		}

		camera_.Initialize();
		ModelBatcher::GetInstance()->SetCamera(&camera_);   // まとめ描画で使うカメラ(最初に1回だけ)
		camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-10.0f } };
		activeCameraWorldPosition_ = camera_.transform_.translate;

		LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

		sound_ = Engine::LoadSound(GetEngineResourcePath("sanpo.wav"));
	}

	// 毎フレーム: 更新
	void Update() override {
		Engine::PlayAudio(sound_, true, 0.1f, 1.0f);

		/*==================================
		　　　　　更新処理
		===================================*/
		// Object3D: 値を変えるだけでよい(行列の転送も、描画の登録も、エンジンが自動で行う)
		testObject_->transform.rotation_.y += 0.02f;
		if (fadeAuto_) {
			fadeAlpha_ -= TimeManager::GetUnscaledDeltaTime() * 0.5f;
			if (fadeAlpha_ < 0.0f) {
				fadeAlpha_ = 1.0f;
			}
		}
		fadeObject_->GetMaterial()->SetColor({ 1.0f, 0.5f, 0.5f, fadeAlpha_ });

		//WorldTransformの更新
		fanceTransform_.TransferMatrix();
		for (int i = 0; i < batchCount_; ++i) {
			batchTransforms_[i].TransferMatrix();
		}

#ifdef USE_IMGUI
		//デバックカメラ
		if (Input::IsKeyTrigger(DIK_SPACE)) {
			isDebugCameraActive_ = !isDebugCameraActive_;
		}
#endif

		if (isDebugCameraActive_) {
			debugCamera_.Update();

			// デバッグカメラの行列だけをcameraにコピーする
			camera_.matView = debugCamera_.GetCamera().matView;
			camera_.matProjection = debugCamera_.GetCamera().matProjection;
			camera_.TransferMatrix();

			activeCameraWorldPosition_ = debugCamera_.GetCamera().GetWorldPosition();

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
		if (showSprite_)  sprite_->Draw();
		if (showPlane_)   fanceModel_->Draw(fanceTransform_, camera_);

		for (int i = 0; i < batchCount_; ++i) {
			const Material* material = useInstanceColor_ ? &batchMaterials_[i] : nullptr;
			if (useBatch_) {
				// 注文を出すだけ。実際に描かれるのは、EndFrameの中
				ModelBatcher::GetInstance()->Submit(fanceModel_, batchTransforms_[i], material, -1, static_cast<RenderQueue>(batchQueueIndex_));
			}
			else {
				// 今までの描き方(1個ずつ、その場で描く)
				fanceModel_->Draw(batchTransforms_[i], camera_, material);
			}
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

		if (ImGui::CollapsingHeader("Texture switching", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Sphere", &showPlane_);
			ImGui::Checkbox("Sprite", &showSprite_);

		}

		if (ImGui::CollapsingHeader("Batch Test", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Use Batch (Submit)", &useBatch_);
			ImGui::Checkbox("Per-instance color", &useInstanceColor_);
			ImGui::SliderInt("Count", &batchCount_, 0, kBatchMax);

			// 半透明の確認用: 描画の種類と、インスタンスごとのαを切り替える(αは"Per-instance color"がONのときだけ効く)
			static const char* const kQueueNames[] = { "Opaque", "AlphaTest", "Transparent" };
			ImGui::Combo("Queue", &batchQueueIndex_, kQueueNames, IM_ARRAYSIZE(kQueueNames));
			if (ImGui::SliderFloat("Instance Alpha", &batchAlpha_, 0.0f, 1.0f)) {
				// 全インスタンスのMaterialのαを書き換える(色はStartのときと同じ)
				for (int i = 0; i < kBatchMax; ++i) {
					const float t = static_cast<float>(i) / kBatchMax;
					batchMaterials_[i].SetColor({ 1.0f - t, t, 0.5f, batchAlpha_ });
				}
			}

			// DrawInstanced を呼ぶ回数の目安(メッシュ数 × 区切りの数)
			const int meshCount = static_cast<int>(fanceModel_->GetMeshCount());
			const int chunkCount = (batchCount_ + 255) / 256;
			ImGui::Text("DrawCall (expected): %d", useBatch_ ? meshCount * chunkCount : meshCount * batchCount_);
		}

		if (ImGui::CollapsingHeader("Object3D Test", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Show Opaque Object", &testObject_->isVisible);
			ImGui::Checkbox("Show Fade Object", &fadeObject_->isVisible);
			ImGui::SliderFloat("Fade Alpha", &fadeAlpha_, 0.0f, 1.0f); // 1.0未満の間、自動で半透明になる
			ImGui::Checkbox("Auto Fade", &fadeAuto_);
		}

		if (ImGui::CollapsingHeader("BlendMode", ImGuiTreeNodeFlags_DefaultOpen)) {
			if (ImGui::Combo("3D BlendMode", &blendMode3DIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode3D(static_cast<BlendMode>(blendMode3DIndex_));
			}
			if (ImGui::Combo("2D BlendMode", &blendMode2DIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode2D(static_cast<BlendMode>(blendMode2DIndex_));
			}
		}

		ImGui::End();

		// ── シーンごとのウィンドウ(タブで切り替え) ──
		ImGui::Begin("Scene Inspector");

		if (ImGui::BeginTabBar("SceneTabs")) {

			if (ImGui::BeginTabItem("Fance")) {
				fanceModel_->DrawImGui(fanceTransform_, "MultiMaterial");
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Sprite")) {
				sprite_->DrawImGui("Sprite");
				ImGui::EndTabItem();
			}


			ImGui::EndTabBar();
		}

		ImGui::End();
	}
#endif

	/*==========
	変数の宣言
	===========*/
	std::unique_ptr<Sprite> sprite_;
	bool showSprite_ = true;

	//バニー
	ObjModel* fanceModel_ = nullptr;   // 借りているだけ(持ち主はModelManager。deleteしない)
	WorldTransform fanceTransform_;
	bool showPlane_ = true;

	// ── Object3D(自動登録・自動描画)のテスト用 ──
	// モデルの持ち主はModelManager(Engine::Finalizeまで生きる)なので、Object3Dより先に壊れる心配はない
	std::unique_ptr<Object3D> testObject_;   // 不透明(Materialなし)
	std::unique_ptr<Object3D> fadeObject_;   // 固有Materialあり(αで半透明)
	float fadeAlpha_ = 1.0f;
	bool fadeAuto_ = false;

	// ── バッチ描画(インスタンシング)のテスト用 ──
	static constexpr int kBatchMax = 10000;   // 256を超える数にして、256個ずつの分割もテストする
	std::unique_ptr<WorldTransform[]> batchTransforms_;
	std::unique_ptr<Material[]> batchMaterials_;
	int batchCount_ = 1;              // 今フレームで描く数
	bool useBatch_ = true;            // true: Submit(まとめ描画)、false: 今までのDraw
	bool useInstanceColor_ = false;   // true: インスタンスごとの色を使う
	int  batchQueueIndex_ = 1;        // 描画の種類(0:Opaque 1:AlphaTest 2:Transparent)。1は今までの動作
	float batchAlpha_ = 1.0f;         // インスタンスごとのMaterialのα(1.0で今までと同じ)

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity_ = 1.0f;

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;
	Vector3 activeCameraWorldPosition_{};

	int blendMode3DIndex_ = kBlendModeNormal;
	int blendMode2DIndex_ = kBlendModeNormal;

	static constexpr const char* kBlendModeNames[] = {
	  "None",
	  "Normal",
	  "Add",
	  "Subtract",
	  "Multiply",
	  "Screen",
	};

	int sound_ = 0;
};


//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<MyGame>(L"CG2");

	return 0;
}

#include<Windows.h>
#include<Engine.h>
#include <../externals/imgui/imgui.h>


//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 1. エンジンの初期化
	Engine::Initialize(L"CG2");

	int uvChecker = Engine::LoadTexture(GetEngineResourcePath("2D/uvChecker.png"));


	/*==========
	変数の宣言
	===========*/
	Sprite* sprite_ = nullptr;
	sprite_ = Sprite::Create(uvChecker, { 125, 125 });
	bool showSprite = true;


	//バニー
	ObjModel* fanceModel = ObjModel::CreateFromOBJ(GetEngineResourcePath("3D"), "suzanne.obj");
	WorldTransform fanceTransform;
	fanceTransform.Initialize();
	bool showPlane = true;

	// ── バッチ描画(インスタンシング)のテスト用 ──
	constexpr int kBatchMax = 10000;   // 256を超える数にして、256個ずつの分割もテストする
	auto batchTransforms = std::make_unique<WorldTransform[]>(kBatchMax);
	auto batchMaterials = std::make_unique<Material[]>(kBatchMax);
	for (int i = 0; i < kBatchMax; ++i) {
		batchTransforms[i].Initialize();
		// 30列の格子状に並べる
		batchTransforms[i].translation_ = {
			static_cast<float>(i % 30 - 15) * 2.5f,
			static_cast<float>(i / 30) * 2.5f,
			5.0f };

		batchMaterials[i].Initialize();
		// インスタンスごとに色を変える(赤から緑へ)
		const float t = static_cast<float>(i) / kBatchMax;
		batchMaterials[i].SetColor({ 1.0f - t, t, 0.5f, 1.0f });
	}
	int batchCount = 1;            // 今フレームで描く数
	bool useBatch = true;            // true: Submit(まとめ描画)、false: 今までのDraw
	bool useInstanceColor = false;   // true: インスタンスごとの色を使う


	Vector4 lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity = 1.0f;

	Camera camera;
	DebugCamera debugCamera;
	bool isDebugCameraActive = false;
	camera.Initialize();
	ModelBatcher::GetInstance()->SetCamera(&camera);   // まとめ描画で使うカメラ(最初に1回だけ)
	camera.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-10.0f } };
	Vector3 activeCameraWorldPosition = camera.transform_.translate;

	int blendMode3DIndex = kBlendModeNormal;
	int blendMode2DIndex = kBlendModeNormal;

	const char* kBlendModeNames[] = {
	  "None",
	  "Normal",
	  "Add",
	  "Subtract",
	  "Multiply",
	  "Screen",
	};

	//ウィンドウのxボタンがおされるまでループ
	while (Engine::ProcessMessage()) {

		// フレーム開始
		Engine::BeginFrame();
		/*==================================
		　　　　　更新処理
		===================================*/
		//WorldTransformの更新
		fanceTransform.TransferMatrix();
		for (int i = 0; i < batchCount; ++i) {
			batchTransforms[i].TransferMatrix();
		}

#ifdef USE_IMGUI
		//デバックカメラ
		if (Input::IsKeyTrigger(DIK_SPACE)) {
			isDebugCameraActive = !isDebugCameraActive;
		}
#endif

		if (isDebugCameraActive) {
			debugCamera.Update();

			// デバッグカメラの行列だけをcameraにコピーする
			camera.matView = debugCamera.GetCamera().matView;
			camera.matProjection = debugCamera.GetCamera().matProjection;
			camera.TransferMatrix();

			activeCameraWorldPosition = debugCamera.GetCamera().GetWorldPosition();

		}
		else {
			camera.Update(); // ImGuiで直接camera.transform_をいじる
		}

		//ライト
		Engine::SetDirectionalLight(lightColor, Normalize(lightDirection), lightIntensity);

#ifdef USE_IMGUI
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
			ImGui::DragFloat3("CameraTranslate", &camera.transform_.translate.x, 0.01f, -100.0f, 100.0f);
			ImGui::SliderAngle("CameraRotateX", &camera.transform_.rotate.x);
			ImGui::SliderAngle("CameraRotateY", &camera.transform_.rotate.y);
			ImGui::SliderAngle("CameraRotateZ", &camera.transform_.rotate.z);
		}

		if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::ColorEdit4("LightColor", &lightColor.x);
			ImGui::DragFloat3("LightDirection", &lightDirection.x, 0.01f, -1.0f, 1.0f);
			ImGui::SliderFloat("Intensity", &lightIntensity, 0.0f, 10.0f);
		}

		if (ImGui::CollapsingHeader("Texture switching", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Sphere", &showPlane);
			ImGui::Checkbox("Sprite", &showSprite);

		}

		if (ImGui::CollapsingHeader("Batch Test", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Use Batch (Submit)", &useBatch);
			ImGui::Checkbox("Per-instance color", &useInstanceColor);
			ImGui::SliderInt("Count", &batchCount, 0, kBatchMax);

			// DrawInstanced を呼ぶ回数の目安(メッシュ数 × 区切りの数)
			const int meshCount = static_cast<int>(fanceModel->GetMeshCount());
			const int chunkCount = (batchCount + 255) / 256;
			ImGui::Text("DrawCall (expected): %d", useBatch ? meshCount * chunkCount : meshCount * batchCount);
		}

		if (ImGui::CollapsingHeader("BlendMode", ImGuiTreeNodeFlags_DefaultOpen)) {
			if (ImGui::Combo("3D BlendMode", &blendMode3DIndex, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode3D(static_cast<BlendMode>(blendMode3DIndex));
			}
			if (ImGui::Combo("2D BlendMode", &blendMode2DIndex, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode2D(static_cast<BlendMode>(blendMode2DIndex));
			}
		}

		ImGui::End();

		// ── シーンごとのウィンドウ(タブで切り替え) ──
		ImGui::Begin("Scene Inspector");

		if (ImGui::BeginTabBar("SceneTabs")) {

			if (ImGui::BeginTabItem("Fance")) {
				fanceModel->DrawImGui(fanceTransform, "MultiMaterial");
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Sprite")) {
				sprite_->DrawImGui("Sprite");
				ImGui::EndTabItem();
			}


			ImGui::EndTabBar();
		}

		ImGui::End();
#endif


		/*==================================
		　　　　　描画処理
		===================================*/
		if (showSprite)        sprite_->Draw();
		if (showPlane)       fanceModel->Draw(fanceTransform, camera);

		for (int i = 0; i < batchCount; ++i) {
			const Material* material = useInstanceColor ? &batchMaterials[i] : nullptr;
			if (useBatch) {
				// 注文を出すだけ。実際に描かれるのは、EndFrameの中
				ModelBatcher::GetInstance()->Submit(fanceModel, batchTransforms[i], material, -1, RenderQueue::AlphaTest);
			}
			else {
				// 今までの描き方(1個ずつ、その場で描く)
				fanceModel->Draw(batchTransforms[i], camera, material);
			}
		}

		

		// フレーム終了
		Engine::EndFrame();
	}//ループ終わり

	// ライブラリの終了

	delete sprite_;
	delete fanceModel;



	Engine::Finalize();


	return 0;
}
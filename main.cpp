#include<Windows.h>
#include"Engine/Engine.h"
#include <../externals/imgui/imgui.h>
#include "Engine/DirectX/Debug/DebugLayer.h"

// リソースリークを検出するための仕組み
// mainの一番最初に作ることで、一番最後にデストラクタが呼ばれるようにする
struct D3DResourceLeakChecker {
	~D3DResourceLeakChecker() {
		ReportLiveObjects();
	}
};

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	D3DResourceLeakChecker leakCheck;

	// 1. エンジンの初期化
	Engine::Initialize(L"CG2");
	{
		// 音声データの読み込み
		int bgmHandle = Engine::LoadSound("Resources/maou_14_shining_star.mp3");

		int uvChecker = Engine::LoadTexture("Resources/2D/uvChecker.png");
		int monsterBall = Engine::LoadTexture("Resources/2D/monsterBall.png");
		int whiteWatercolor = Engine::LoadTexture("Resources/2D/WhiteWatercolor.png");

		// 表示名とハンドルのペアでリスト化
		std::vector<std::pair<std::string, uint32_t>> textureOptions = {
			{ "UVChecker", static_cast<uint32_t>(uvChecker) },
			{ "monsterBall", static_cast<uint32_t>(monsterBall) },
			{ "whiteWatercolor", static_cast<uint32_t>(whiteWatercolor) },
		};

		/*==========
		変数の宣言
		===========*/
		//バニー
		ObjModel* bunnyModel = ObjModel::CreateFromOBJ("resources/3D","bunny.obj");
		WorldTransform bunnyTransform;
		bunnyTransform.Initialize();
		bool showBunny = false;

		//ティーポット
		ObjModel* teapotModel = ObjModel::CreateFromOBJ("resources/3D", "teapot.obj");
		WorldTransform teapotTransform;
		teapotTransform.Initialize();
		bool showTeapot = false;

		//マルチメッシュ
		ObjModel* multiMeshlModel = ObjModel::CreateFromOBJ("resources/3D", "multiMesh.obj");
		WorldTransform multiMeshTransform;
		multiMeshTransform.Initialize();
		bool showMultiMesh = false;

		//マルチマテリアル
		ObjModel* multiMaterialModel = ObjModel::CreateFromOBJ("resources/3D", "multiMaterial.obj");
		WorldTransform multiMaterialTransform;
		multiMaterialTransform.Initialize();
		bool showMultiMaterial = false;

		//スザンヌ
		ObjModel* suzanneModel = ObjModel::CreateFromOBJ("resources/3D", "suzanne.obj");
		WorldTransform suzanneTransform;
		suzanneTransform.Initialize();
		bool showSuzanne = false;

		Sprite* sprite_ = nullptr;
		sprite_ = Sprite::Create(uvChecker, { 125, 125 });
		bool showSprite = true;

		WorldTransform sphereTransform;
		sphereTransform.Initialize();
		Material material;
		material.Initialize();
		bool showSphere = true;

		Vector4 lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };
		float   lightIntensity = 1.0f;

		Camera camera;
		DebugCamera debugCamera;
		bool isDebugCameraActive = false;
		camera.Initialize();
		camera.transform_ = { {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} };
		Vector3 activeCameraWorldPosition = camera.transform_.translate;


		LineDrawer* lineDrawer = LineDrawer::GetInstance();
		lineDrawer->SetCamera(&camera);

		//サウンド再生
		Engine::PlayAudio(bgmHandle, true, 0.2f, 1.0f);

		//ウィンドウのxボタンがおされるまでループ
		while (Engine::ProcessMessage()) {

			// フレーム開始
			Engine::BeginFrame();
			/*==================================
			　　　　　更新処理
			===================================*/

			//WorldTransformの更新
			bunnyTransform.TransferMatrix();
			teapotTransform.TransferMatrix();
			multiMeshTransform.TransferMatrix();
			multiMaterialTransform.TransferMatrix();
			suzanneTransform.TransferMatrix();
			sphereTransform.TransferMatrix();

			lineDrawer->AddLine(bunnyTransform.translation_, teapotTransform.translation_, 0xFF0000FF);
			lineDrawer->AddLine(teapotTransform.translation_, multiMeshTransform.translation_, 0xFF0000FF);

			//サウンド
			//キービードの１or　padのA
			if (Input::IsKeyTrigger(DIK_1) || Input::IsPadButtonTrigger(XINPUT_GAMEPAD_A)) {
				Engine::PauseAudio(bgmHandle);//一時停止
			}

			//キービードの2or　padのB
			if (Input::IsKeyTrigger(DIK_2) || Input::IsPadButtonTrigger(XINPUT_GAMEPAD_B)) {
				Engine::ResumeAudio(bgmHandle);//再生開始
			}


			//デバックカメラ
			if (Input::IsKeyTrigger(DIK_SPACE)) {
				isDebugCameraActive = !isDebugCameraActive;
			}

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
			ImGui::Begin("Scene Control");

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
				ImGui::Checkbox("Sphere", &showSphere);
				ImGui::Checkbox("Sprite", &showSprite);
				ImGui::Checkbox("Utah Teapot", &showTeapot);
				ImGui::Checkbox("Stanford Bunny", &showBunny);
				ImGui::Checkbox("MultiMesh", &showMultiMesh);
				ImGui::Checkbox("MultiMaterial", &showMultiMaterial);
				ImGui::Checkbox("Suzanne", &showSuzanne);
			}

			ImGui::End();

			// ── シーンごとのウィンドウ(タブで切り替え) ──
			ImGui::Begin("Scene Inspector");

			if (ImGui::BeginTabBar("SceneTabs")) {

				if (ImGui::BeginTabItem("Sphere")) {
					ImGui::DragFloat3("Translate", &sphereTransform.translation_.x, 0.01f);
					ImGui::DragFloat3("Rotate", &sphereTransform.rotation_.x, 0.01f);
					ImGui::DragFloat3("Scale", &sphereTransform.scale_.x, 0.01f);
					material.DrawImGui("Material");
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Sprite")) {
					sprite_->DrawImGui("Sprite");
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Utah Teapot")) {
					teapotModel->DrawImGui(teapotTransform, "Teapot");
					teapotModel->DrawTextureSwitchImGui(textureOptions);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Stanford Bunny")) {
					bunnyModel->DrawImGui(bunnyTransform, "Bunny");
					bunnyModel->DrawTextureSwitchImGui(textureOptions);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("MultiMesh")) {
					multiMeshlModel->DrawImGui(multiMeshTransform, "MultiMesh");
					multiMeshlModel->DrawTextureSwitchImGui(textureOptions);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("MultiMaterial")) {
					multiMaterialModel->DrawImGui(multiMaterialTransform, "MultiMaterial");
					multiMaterialModel->DrawTextureSwitchImGui(textureOptions);
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Suzanne")) {
					suzanneModel->DrawImGui(suzanneTransform, "Suzanne");
					suzanneModel->DrawTextureSwitchImGui(textureOptions);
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
			if (showSphere)        Engine::DrawSphere(sphereTransform, camera, &material,uvChecker);
			if (showBunny)         bunnyModel->Draw(bunnyTransform, camera);
			if (showTeapot)        teapotModel->Draw(teapotTransform, camera);
			if (showMultiMesh)     multiMeshlModel->Draw(multiMeshTransform, camera);
			if (showMultiMaterial) multiMaterialModel->Draw(multiMaterialTransform, camera);
			if (showSuzanne)       suzanneModel->Draw(suzanneTransform, camera);


			// フレーム終了
			Engine::EndFrame();
		}//ループ終わり

		// ライブラリの終了

		delete sprite_;

		delete bunnyModel;
		delete teapotModel;
		delete multiMeshlModel;
		delete multiMaterialModel;
		delete suzanneModel;
	}
	Engine::Finalize();


	return 0;
}
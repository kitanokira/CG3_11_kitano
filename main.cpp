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

		int uvChecker = Engine::LoadTexture("Resources/monsterBall.png");

		/*==========
		変数の宣言
		===========*/
		//バニー
		ObjModel* bunnyModel = ObjModel::CreateFromOBJ("resources/evaluationTaskResources", "bunny.obj");
		WorldTransform bunnyTransform;
		bunnyTransform.Initialize();

		//ティーポット
		ObjModel* teapotModel = ObjModel::CreateFromOBJ("resources/evaluationTaskResources", "teapot.obj");
		WorldTransform teapotTransform;
		teapotTransform.Initialize();

		//マルチメッシュ
		ObjModel* multiMeshlModel = ObjModel::CreateFromOBJ("resources/evaluationTaskResources", "multiMesh.obj");
		WorldTransform multiMeshTransform;
		multiMeshTransform.Initialize();

		//マルチマテリアル
		ObjModel* multiMaterialModel = ObjModel::CreateFromOBJ("resources/evaluationTaskResources", "multiMaterial.obj");
		WorldTransform multiMaterialTransform;
		multiMaterialTransform.Initialize();

		//スザンヌ
		ObjModel* suzanneModel = ObjModel::CreateFromOBJ("resources/evaluationTaskResources", "suzanne.obj");
		WorldTransform suzanneTransform;
		suzanneTransform.Initialize();

		Sprite* sprite_ = nullptr;
		sprite_ = Sprite::Create(uvChecker, { 125, 125 });

		WorldTransform sphereTransform;
		sphereTransform.Initialize();
		Material material;
		material.Initialize();

		Vector4 lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };
		float   lightIntensity = 1.0f;

		Camera camera;
		DebugCamera debugCamera;
		bool isDebugCameraActive = false;
		camera.Initialize();
		camera.transform_ = { {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} };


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

			//サウンド
			if (Input::IsKeyTrigger(DIK_1)) {
				Engine::PauseAudio(bgmHandle);//一時停止
			}

			if (Input::IsKeyTrigger(DIK_2)) {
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


			}
			else {
				camera.Update(); // ImGuiで直接camera.transform_をいじる
			}

			//ライト
			Engine::SetDirectionalLight(lightColor, Normalize(lightDirection), lightIntensity);


#ifdef USE_IMGUI
			ImGui::Begin("Triangle Inspector");
			//カメラ
			if (ImGui::CollapsingHeader("Camera")) {
				ImGui::DragFloat3("CameraTranslate", &camera.transform_.translate.x, 0.01f, -100.0f, 100.0f);
				ImGui::SliderAngle("CameraRotateX", &camera.transform_.rotate.x);
				ImGui::SliderAngle("CameraRotateY", &camera.transform_.rotate.y);
				ImGui::SliderAngle("CameraRotateZ", &camera.transform_.rotate.z);
			}

			//マルチマテリアル
			multiMaterialModel->DrawImGui(multiMaterialTransform, "MultiMaterial");

			//ライト
			if (ImGui::CollapsingHeader("Light")) {
				ImGui::ColorEdit4("LightColor", &lightColor.x);
				ImGui::DragFloat3("LightDirection", &lightDirection.x, 0.01f, -1.0f, 1.0f);
				ImGui::SliderFloat("Intensity", &lightIntensity, 0.0f, 10.0f);
			}

			ImGui::End();
#endif

			/*==================================
			　　　　　描画処理
			===================================*/
			sprite_->Draw();

			Engine::DrawSphere(sphereTransform, camera, &material);

			bunnyModel->Draw(bunnyTransform, camera);

			teapotModel->Draw(teapotTransform, camera);

			multiMeshlModel->Draw(multiMeshTransform, camera);

			multiMaterialModel->Draw(multiMaterialTransform, camera);

			suzanneModel->Draw(suzanneTransform, camera);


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
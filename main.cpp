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

		// ObjModelの読み込み multiMaterial suzanne
		ObjModel* planeModel = ObjModel::CreateFromOBJ("resources/evaluationTaskResources", "multiMesh.obj");

		// 音声データの読み込み
		int bgmHandle = Engine::LoadSound("Resources/maou_14_shining_star.mp3");

		int uvChecker = Engine::LoadTexture("Resources/monsterBall.png");

		Sprite* sprite_ = nullptr;
		sprite_ = Sprite::Create(uvChecker, { 100, 100 });

		/*==========
		変数の宣言
		===========*/
		WorldTransform baseTransform;
		baseTransform.Initialize();


		Transform uvTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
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
		Engine::PlayAudio(bgmHandle, true, 0.8f, 1.0f);
		//ウィンドウのxボタンがおされるまでループ
		while (Engine::ProcessMessage()) {

			// フレーム開始
			Engine::BeginFrame();
			/*==================================
			　　　　　更新処理
			===================================*/

			//サウンド
			if (Input::IsKeyTrigger(DIK_1)) {
				Engine::PauseAudio(bgmHandle);//一時停止
			}

			if (Input::IsKeyTrigger(DIK_2)) {
				Engine::ResumeAudio(bgmHandle);//再生開始
			}

			baseTransform.TransferMatrix();

			material.SetUVTransform(uvTransform);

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

			if (ImGui::CollapsingHeader("obj")) {

				ImGui::SliderAngle("ObjTranslationX", &baseTransform.translation_.x);
				ImGui::SliderAngle("ObjTranslationY", &baseTransform.translation_.y);
				ImGui::SliderAngle("ObjTranslationZ", &baseTransform.translation_.z);

				ImGui::SliderAngle("ObjRotateX", &baseTransform.rotation_.x);
				ImGui::SliderAngle("ObjRotateY", &baseTransform.rotation_.y);
				ImGui::SliderAngle("ObjRotateZ", &baseTransform.rotation_.z);
			}


			//uv
			if (ImGui::CollapsingHeader("Sprite UV")) {
				ImGui::DragFloat2("UBTransform", &uvTransform.translate.x, 0.01f, -10.0f, 10.0f);
				ImGui::DragFloat2("UVScale", &uvTransform.scale.x, 0.01f, -10.0f, 10.0f);
				ImGui::SliderAngle("UVRotate", &uvTransform.rotate.z);
			}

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

			planeModel->Draw(baseTransform, camera,uvChecker);


			// フレーム終了
			Engine::EndFrame();
		}//ループ終わり

		// ライブラリの終了

		delete sprite_;
		delete planeModel;
	}
	Engine::Finalize();


	return 0;
}
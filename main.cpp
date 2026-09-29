#include<Windows.h>
#include"Engine/Engine.h"
#ifdef USE_IMGUI
#include <../externals/imgui/imgui.h>
#endif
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



		/*==========
		変数の宣言
		===========*/


		Vector4 lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };
		float   lightIntensity = 1.0f;

		Camera camera;
		DebugCamera debugCamera;
		bool isDebugCameraActive = false;
		camera.Initialize();
		camera.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-10.0f } };
		Vector3 activeCameraWorldPosition = camera.transform_.translate;

		assert(false&& "assertのテスト");

		//ウィンドウのxボタンがおされるまでループ
		while (Engine::ProcessMessage()) {

			// フレーム開始
			Engine::BeginFrame();
			/*==================================
			　　　　　更新処理
			===================================*/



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


			ImGui::End();

#endif


			/*==================================
			　　　　　描画処理
			===================================*/


			// フレーム終了
			Engine::EndFrame();
		}//ループ終わり

		// ライブラリの終了

	}

	Engine::Finalize();


	return 0;
}
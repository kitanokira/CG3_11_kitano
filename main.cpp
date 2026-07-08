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
	Engine* engine = new Engine();
	engine->Initialize(L"CG2");


	// ObjModelの読み込み
	ObjModel* planeModel = engine->LoadObj("resources", "axis.obj");

	// 音声データの読み込み
	int bgmHandle = engine->LoadSound("Resources/maou_14_shining_star.mp3");

	int uvChecker = engine->LoadTexture("Resources/uvChecker.png");
	/*==========
	変数の宣言
	===========*/
	Transform transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	//Transform cameraTransform = { {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} };
	Transform spriteTransform{ {0.6f,0.6f,0.6f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	Transform uvTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };

	Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };

	Vector4 lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity = 1.0f;

	Camera camera;
	DebugCamera debugCamera;
	bool isDebugCameraActive = false;
	camera.transform_ = { {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} };

	//サウンド再生
	engine->PlayAudio(bgmHandle, true, 0.8f, 1.0f);
	//ウィンドウのxボタンがおされるまでループ
	while (engine->ProcessMessage()) {

		// フレーム開始
		engine->BeginFrame();
		/*==================================
		　　　　　更新処理
		===================================*/

		if (Input::IsKeyTrigger(DIK_1)) {
			engine->PauseAudio(bgmHandle);//一時停止
		}

		if (Input::IsKeyTrigger(DIK_2)) {
			engine->ResumeAudio(bgmHandle);//再生開始
		}

		if (Input::IsKeyTrigger(DIK_SPACE)) {
			isDebugCameraActive = !isDebugCameraActive;
		}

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
			ImGui::SliderAngle("ObjRotateX", &transform.rotate.x);
			ImGui::SliderAngle("ObjRotateY", &transform.rotate.y);
			ImGui::SliderAngle("ObjRotateZ", &transform.rotate.z);
		}

		//カラー変更
		if (ImGui::CollapsingHeader("Color Settings")) {
			ImGui::ColorEdit4("Triangle Color", &color.x);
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
		if (isDebugCameraActive) {
			debugCamera.Update();

			// デバッグカメラの行列だけをcameraにコピーする
			camera.matView = debugCamera.GetCamera().matView;
			camera.matProjection = debugCamera.GetCamera().matProjection;

		}
		else {
			camera.Update(); // ImGuiで直接camera.transform_をいじる
		}

		engine->SetDirectionalLight(lightColor, Normalize(lightDirection), lightIntensity);

		/*==================================
		　　　　　描画処理
		===================================*/

		engine->DrawSphere(transform, camera, uvTransform, color, uvChecker);
		engine->DrawObj(planeModel, transform, camera, color);

		// フレーム終了
		engine->EndFrame();
	}//ループ終わり

	// ライブラリの終了

	delete planeModel;
	engine->Finalize();
	delete engine;


	return 0;
}
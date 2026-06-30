#include<Windows.h>
#include"Engine.h"
#include <../externals/imgui/imgui.h>
#include "DirectX/Debug/DebugLayer.h"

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

	// 読み込み	
	engine->LoadTexture("uvChecker", "resources/uvChecker.png");
	engine->LoadTexture("monsterBall", "resources/monsterBall.png");

	std::string currentTexture = "uvChecker";
	std::string monsterBallTexture = "monsterBall";

	// ObjModelの読み込み
	ObjModel* planeModel = engine->LoadObj("resources", "axis.obj");

	/*==========
	変数の宣言
	===========*/
	Transform transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,1.0f} };
	Transform cameraTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} };
	Transform spriteTransform{ {0.6f,0.6f,0.6f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	Transform uvTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };

	Vector4 triangleColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	Vector4 lightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity = 1.0f;

	// ループ前に変数追加
	bool useMonsterBall = true;

	//ウィンドウのxボタンがおされるまでループ
	while (engine->ProcessMessage()) {

		// フレーム開始
		engine->BeginFrame();
		/*==================================
		　　　　　更新処理
		===================================*/
		//transform.rotate.y += 0.03f;


#ifdef USE_IMGUI
		ImGui::Begin("Triangle Inspector");
		//カメラ
		if (ImGui::CollapsingHeader("Camera")) {
			ImGui::DragFloat3("CameraTranslate", &cameraTransform.translate.x, 0.01f, -100.0f, 100.0f);
			ImGui::SliderAngle("CameraRotateX", &cameraTransform.rotate.x);
			ImGui::SliderAngle("CameraRotateY", &cameraTransform.rotate.y);
			ImGui::SliderAngle("CameraRotateZ", &cameraTransform.rotate.z);
		}

		if (ImGui::CollapsingHeader("obj")) {
			ImGui::SliderAngle("ObjRotateX", &transform.rotate.x);
			ImGui::SliderAngle("ObjRotateY", &transform.rotate.y);
			ImGui::SliderAngle("ObjRotateZ", &transform.rotate.z);
		}

		//カラー変更
		if (ImGui::CollapsingHeader("Color Settings")) {
			ImGui::ColorEdit4("Triangle Color", &triangleColor.x);
		}

		//テクスチャ変更
		if (ImGui::CollapsingHeader("Texture")) {
			ImGui::Checkbox("useMonsterBall", &useMonsterBall);
		}

		//uv
		if (ImGui::CollapsingHeader("Sprite UV")) {
			ImGui::DragFloat2("UBTransform",&uvTransform.translate.x,0.01f,-10.0f,10.0f);
			ImGui::DragFloat2("UVScale",&uvTransform.scale.x,0.01f,-10.0f,10.0f);
			ImGui::SliderAngle("UVRotate",&uvTransform.rotate.z);
		}

		if (ImGui::CollapsingHeader("Light")) {
			ImGui::ColorEdit4("LightColor", &lightColor.x);
			ImGui::DragFloat3("LightDirection", &lightDirection.x, 0.01f, -1.0f, 1.0f);
			ImGui::SliderFloat("Intensity", &lightIntensity, 0.0f, 10.0f);
		}

		ImGui::End();


#endif
		engine->SetDirectionalLight(lightColor, Normalize(lightDirection), lightIntensity);

		/*==================================
		　　　　　描画処理
		===================================*/
		std::string textureName = useMonsterBall ? "monsterBall" : "uvChecker";


		engine->DrawSphere(transform, cameraTransform, uvTransform, triangleColor, textureName);

		engine->DrawSprite(spriteTransform, uvTransform,triangleColor, textureName);

		
		// フレーム終了
		engine->EndFrame();
	}//ループ終わり

	// ライブラリの終了

	delete planeModel;
	engine->Finalize();
	delete engine;


	return 0;
}
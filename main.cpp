#include<Windows.h>
#include"Engine.h"
#include <../externals/imgui/imgui.h>

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// 1. エンジンの初期化
	Engine* engine = new Engine();
	engine->Initialize(L"CG2");

	// 読み込み	
	engine->LoadTexture("uvChecker", "resources/uvChecker.png");
	engine->LoadTexture("monsterBall", "resources/monsterBall.png");

	std::string currentTexture = "uvChecker";
	std::string monsterBallTexture = "monsterBall";
	/*==========
	変数の宣言
	===========*/
	Transform transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,1.0f} };
	Transform cameraTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-5.0f} };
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
		transform.rotate.y += 0.03f;


#ifdef USE_IMGUI
		ImGui::Begin("Triangle Inspector");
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
		// 3D三角形の描画
		engine->DrawSphere(transform, cameraTransform, uvTransform, triangleColor, textureName);

		engine->DrawSprite(spriteTransform,uvTransform,triangleColor, currentTexture);
		// フレーム終了
		engine->EndFrame();
	}//ループ終わり

	// ライブラリの終了
	engine->Finalize();
	delete engine;


	return 0;
}
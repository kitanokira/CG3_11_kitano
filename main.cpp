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
	Transform transformSprite = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {-2.0f, 0.0f, 1.0f} };

	Vector4 triangleColor = { 1.0f, 1.0f, 1.0f, 1.0f };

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
		ImGui::DragFloat4("Triangle Color", &triangleColor.x, 0.01f);

		ImGui::DragFloat3("Sprite Translate", &transformSprite.translate.x, 1.0f);

		ImGui::Checkbox("useMonsterBall", &useMonsterBall);
		ImGui::End();


#endif

		/*==================================
		　　　　　描画処理
		===================================*/
		std::string textureName = useMonsterBall ? "monsterBall" : "uvChecker";
		// 3D三角形の描画
		engine->DrawSphere(transform, cameraTransform, triangleColor, textureName);
		engine->DrawSprite(transformSprite, triangleColor, currentTexture);

		// フレーム終了
		engine->EndFrame();
	}//ループ終わり

	// ライブラリの終了
	engine->Finalize();
	delete engine;


	return 0;
}
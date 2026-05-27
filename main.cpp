#include<Windows.h>
#include"WIndow/WinApp/WinApp.h"
#include"Utility/StringUtil.h"//Log
#include"DirectX/DirectXCommon.h"
#include"Dump/ExceptionHandler.h"
#include"DirectX/DXCManager/DXCManager.h"
#include"DirectX/Triangle/Triangle.h"
#include"ImguiManager.h"
#include"TextureManager.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	SetExceptionHandler();

	// COMの初期化
	CoInitializeEx(0, COINIT_MULTITHREADED);

	// ログのディレクトリーを用意する
	std::filesystem::create_directory("logs");
	// 1. Windowsの初期化
	WinApp* winApp = new WinApp();
	winApp->Initialize(L"CG2");
	HWND hwnd = winApp->GetHwnd();

	// DirectX初期化
	DirectXCommon* directXCommon = new DirectXCommon();

	/*=====================
	  DXC初期化
	====================*/
	DXCManager* dxcManager = new DXCManager();
	Triangle* triangle = new Triangle(directXCommon->GetDevice(), dxcManager);
	directXCommon->Initializer(hwnd);

	/*===================
	TextureManagerの初期化
	====================*/
	// 初期化
	TextureManager::Initialize(
		directXCommon->GetDevice(),
		directXCommon->GetCommandList(),
		directXCommon->GetSrvDescriptorHeap());
	// 読み込み
	TextureManager::Load("uvChecker", "resources/uvChecker.png");

	directXCommon->ExecuteCommandList();

	TextureManager::ReleaseIntermediateResources();

	triangle->SetTexture(TextureManager::GetSRVHandle("uvChecker"));

	/*==========
	変数の宣言
	===========*/
	Transform transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	Transform cameraTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-5.0f} };

	Vector4 triangleColor = { 1.0f, 1.0f, 1.0f, 1.0f };

#ifdef USE_IMGUI
	InitializeImGui(
		hwnd,
		directXCommon->GetDevice(),
		2,
		DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
		directXCommon->GetSrvDescriptorHeap()
	);
#endif

	//ウィンドウのxボタンがおされるまでループ
	while (winApp->ProcessMessage()) {
		directXCommon->BeginFrame();

		// フレーム開始
#ifdef USE_IMGUI
		FrameStartImGui();
#endif
		/*==================================
		　　　　　更新処理
		===================================*/
		transform.rotate.y += 0.03f;
		triangle->Update(transform,cameraTransform);

		triangle->UpdateSprite();

#ifdef USE_IMGUI
		// ImGuiのUI処理（ここを後で自分のUIに置き換える）
		ImGui::ShowDemoWindow();

		ImGui::Begin("Triangle Inspector");
		ImGui::DragFloat4("Triangle Color", &triangleColor.x, 0.01f);
		ImGui::DragFloat3("Translate", &transform.translate.x, 0.01f);
		ImGui::DragFloat3("Rotate", &transform.rotate.x, 0.01f);
		ImGui::DragFloat3("Scale", &transform.scale.x, 0.01f);
		ImGui::End();

		// 内部コマンド生成（描画前に必須）
		ImGui::Render();
#endif

		/*==================================
		　　　　　描画処理
		===================================*/
		triangle->Draw(directXCommon->GetCommandList(), triangleColor);

		directXCommon->EndFrame();

	}//ループ終わり

	// 終了処理
#ifdef USE_IMGUI
	FinalizeImGui();
#endif


	TextureManager::Finalize(); // ← まとめてRelease
	delete triangle;
	delete dxcManager;
	delete directXCommon;
	delete winApp;

	// COMの終了処理
	CoUninitialize();

	void ReportLiveObjects();

	return 0;
}
#include<Windows.h>
#include"WIndow/WinApp/WinApp.h"
#include"Utility/StringUtil.h"//Log
#include"DirectX/DirectXCommon.h"
#include"Dump/ExceptionHandler.h"
#include"DirectX/DXCManager/DXCManager.h"
#include"DirectX/Triangle/Triangle.h"
#include"ImguiManager.h"

//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	SetExceptionHandler();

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

	/*==========
	変数の宣言
	===========*/
	Transform transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} };
	Transform cameraTransform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-5.0f} };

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
		// フレーム開始
#ifdef USE_IMGUI
		FrameStartImGui();
#endif

		transform.rotate.y += 0.03f;
		Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
		Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
		Matrix4x4 viewMatrix = Inverse(cameraMatrix);
		Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);
		Matrix4x4 worldViewProjectionMatrix = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

		triangle->Update(worldMatrix);

#ifdef USE_IMGUI
		// ImGuiのUI処理（ここを後で自分のUIに置き換える）
		ImGui::ShowDemoWindow();

		// 内部コマンド生成（描画前に必須）
		ImGui::Render();
#endif
		// 毎フレーム描画
		directXCommon->CommandList(triangle);
	}

	// 終了処理
#ifdef USE_IMGUI
	FinalizeImGui();
#endif

	delete triangle;
	delete dxcManager;
	delete directXCommon;
	delete winApp;

	void ReportLiveObjects();

	return 0;
}
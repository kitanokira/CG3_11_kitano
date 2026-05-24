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

	DirectX::ScratchImage mipImages = TextureManager::LoadTexture("resources/uvChecker.png");
	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();
	ID3D12Resource* textureResource = TextureManager::CreateTextureResource(directXCommon->GetDevice(), metadata);

	ID3D12Resource* intermediateResource = TextureManager::UploadTextureData(
		textureResource, mipImages,
		directXCommon->GetDevice(),
		directXCommon->GetCommandList());

	directXCommon->ExecuteCommandList();

	intermediateResource->Release();

	// SRV作成 → GPUハンドルが返ってくる
	D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU = TextureManager::CreateSRV(
		directXCommon->GetDevice(),
		directXCommon->GetSrvDescriptorHeap(),
		textureResource,
		metadata
	);

	triangle->SetTexture(textureSrvHandleGPU);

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

		transform.rotate.y += 0.03f;
		Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
		Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
		Matrix4x4 viewMatrix = Inverse(cameraMatrix);
		Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);
		Matrix4x4 wVPMatrix = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));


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

		triangle->Draw(directXCommon->GetCommandList(), wVPMatrix, triangleColor);

		directXCommon->EndFrame();

	}//ループ終わり

	// 終了処理
#ifdef USE_IMGUI
	FinalizeImGui();
#endif


	textureResource->Release();
	delete triangle;
	delete dxcManager;
	delete directXCommon;
	delete winApp;

	// COMの終了処理
	CoUninitialize();

	void ReportLiveObjects();

	return 0;
}
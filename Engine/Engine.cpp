#include"Engine.h"
#include "Dump/ExceptionHandler.h"
#include "DirectX/TextureManager/TextureManager.h"
#include "../externals/imgui/ImguiManager.h"
#include "DirectX/Draw/Triangle/Triangle.h" 
#include"DirectX/Draw/Sphere/Sphere.h"
#include"DirectX/Debug/DebugLayer.h"
#include <filesystem>
#include <cstdlib>

// ─── staticメンバ変数の実体定義(追加分) ───
DXCManager* Engine::dxcManager_ = nullptr;
SoundManager Engine::soundManager_;

Triangle* Engine::defaultTriangle_ = nullptr;
Sphere* Engine::defaultSphere_ = nullptr;
//=====================================================
//初期化処理
void Engine::Initialize(const wchar_t* title) {
	SetExceptionHandler();
	HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));

	//コンソールをUTF-8にする
	system("chcp 65001>nul");

	std::filesystem::create_directory("logs");

	/*=====================
	 1. ウィンドウ初期化
	======================*/
	WinApp::GetInstance()->Initialize(title);

	/*=====================
	 2. DirectX初期化
	======================*/
	DirectXCommon::GetInstance()->Initializer(WinApp::GetInstance()->GetHwnd());

	TextureManager::GetInstance()->Initialize(
		DirectXCommon::GetInstance()->GetDevice().Get(),
		DirectXCommon::GetInstance()->GetCommandList().Get(),
		DirectXCommon::GetInstance()->GetSrvDescriptorHeap().Get());

	/*=====================
	 2.5 入力初期化   ← ここがスライドの「DirectX初期化処理の末尾」に対応
	======================*/
	Input::Initialize(WinApp::GetInstance()->GetHInstance(), WinApp::GetInstance()->GetHwnd());

	/*=====================
	 3. 初期化
	======================*/
	dxcManager_ = new DXCManager();

	// 4. エンジン内部で「描画用インスタンス」を1個だけ作って使い回す！
	PipelineManager::GetInstance()->Initialize(DirectXCommon::GetInstance()->GetDevice().Get(), dxcManager_);
	//全体共有ライト
	LightManager::GetInstance()->Initialize();


	//White1x1を制作&保存しておく　これ以上前にモデルを作成してはならない!!
	TextureManager::GetInstance()->CreateWhiteTexture1x1();
	DirectXCommon::GetInstance()->ExecuteCommandList();
	TextureManager::GetInstance()->ReleaseIntermediateResources();

	defaultTriangle_ = new Triangle();
	defaultTriangle_->SetTexture(TextureManager::GetInstance()->GetWhiteTextureSRVHandle());

	defaultSphere_ = new Sphere();
	defaultSphere_->SetTexture(TextureManager::GetInstance()->GetWhiteTextureSRVHandle());

	Sprite::StaticInitialize();

	LineDrawer::GetInstance()->Initialize();


	//サウンド管理を初期化
	soundManager_.Initialize();

	// 6. ImGuiの初期化をエンジンに隠蔽！
#ifdef USE_IMGUI
	InitializeImGui(
		WinApp::GetInstance()->GetHwnd(),
		DirectXCommon::GetInstance()->GetDevice().Get(),
		2,
		DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
		DirectXCommon::GetInstance()->GetSrvDescriptorHeap().Get()
	);
#endif


}


//======================================================
//終了処理
void Engine::Finalize() {
	// 終了処理


#ifdef USE_IMGUI
	FinalizeImGui();
#endif

	delete defaultSphere_;
	delete defaultTriangle_;
	LineDrawer::Terminate();
	Sprite::StaticTerminate();

	LightManager::Terminate();
	PipelineManager::Terminate();

	TextureManager::Terminate();

	delete dxcManager_;
	DirectXCommon::Terminate();
	WinApp::GetInstance()->TerminateWindow();  // ウィンドウを閉じる
	WinApp::GetInstance()->Terminate();

	// リソースリークの確認は、WinMainのローカル変数(Camera等)が全て破棄された後に行いたい。
	// Finalizeの時点ではそれらがまだ生きていてデバイスを参照し続けているため、
	// ここで直接呼ぶと誤検知で止まってしまう。
	// atexitに登録した関数は、WinMainが終了した後に自動で呼ばれる。
	std::atexit(ReportLiveObjects);

	// COMの終了処理
	CoUninitialize();
}

bool Engine::ProcessMessage() {
	return WinApp::GetInstance()->ProcessMessage();
}

//========================================================
//フレーム開始処理
void Engine::BeginFrame() {

	//入力情報の更新
	Input::Update();

	//描画処理前
	DirectXCommon::GetInstance()->PreDraw();

	PipelineManager::GetInstance()->ResetBoundState(); //フレーム頭でバインド状態をリセット

	LineDrawer::GetInstance()->Reset();
	//フレーム開始時に自動でImGuiの受付も始める
#ifdef USE_IMGUI
	FrameStartImGui();
#endif
}

//=============================================
//フレーム終了処理
void Engine::EndFrame() {

	LineDrawer::GetInstance()->Draw();
	// 画面を切り替える直前に、溜まったImGuiのコマンドをレンダリングする
#ifdef USE_IMGUI
	ImGui::Render();
#endif

	// DirectX描画終了
	DirectXCommon::GetInstance()->PostDraw();
}

//===============================================
//描画処理
int Engine::LoadTexture(const std::string& filePath) {
	// 1. 画像ファイルを読み込む
	uint32_t handle = TextureManager::GetInstance()->Load(filePath);

	// 2. 読み込み用のコマンドを即座にGPUに送って実行する（元々mainにあった処理）
	DirectXCommon::GetInstance()->ExecuteCommandList();

	// 3. 読み込みに使った一時的なゴミ（中間リソース）を綺麗に片付ける
	TextureManager::GetInstance()->ReleaseIntermediateResources();

	return static_cast<int>(handle);
}

// ---- 般的なDraw関数関連 ----
void Engine::DrawTriangle(const WorldTransform& worldTransform, const Camera& camera,
	const Material* material, int textureHandle) {

	//PSOとrootsignaterの設定
	PipelineManager::GetInstance()->Bind(DirectXCommon::GetInstance()->GetCommandList().Get(), PipelineKind::Object3D);
	//ライトの設定
	LightManager::GetInstance()->Bind(DirectXCommon::GetInstance()->GetCommandList().Get());
	// スプライトにテクスチャハンドルを渡す
	if (textureHandle >= 0) {
		// テクスチャが明示的に指定された場合のみSRVハンドルに変換して渡す
		D3D12_GPU_DESCRIPTOR_HANDLE handle =
			TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
		defaultTriangle_->Draw(worldTransform, camera, material, &handle);
	}
	else {
		// 省略時はTriangle自身が持つデフォルトテクスチャ(白)にフォールバック
		defaultTriangle_->Draw(worldTransform, camera, material, nullptr);
	}
}

void Engine::DrawSphere(const WorldTransform& worldTransform, const Camera& camera,
	const Material* material, int textureHandle) {

	//PSOとrootsignaterの設定
	PipelineManager::GetInstance()->Bind(DirectXCommon::GetInstance()->GetCommandList().Get(), PipelineKind::Object3D);
	//ライトの設定
	LightManager::GetInstance()->Bind(DirectXCommon::GetInstance()->GetCommandList().Get());
	// スプライトにテクスチャハンドルを渡す
	if (textureHandle >= 0) {
		// テクスチャが明示的に指定された場合のみSRVハンドルに変換して渡す
		D3D12_GPU_DESCRIPTOR_HANDLE handle =
			TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
		defaultSphere_->Draw(worldTransform, camera, material, &handle);
	}
	else {
		defaultSphere_->Draw(worldTransform, camera, material, nullptr);
	}

}

// ---- サウンド関連 ----
int Engine::LoadSound(const std::string& filePath) {
	return static_cast<int>(soundManager_.LoadWave(filePath));
}

void Engine::PlayAudio(int soundHandle, bool loopFlag, float volume, float pitch) {
	soundManager_.PlayWave(static_cast<uint32_t>(soundHandle), loopFlag, volume, pitch);
}

void Engine::StopAudio(int soundHandle) {
	soundManager_.StopWave(static_cast<uint32_t>(soundHandle));
}

void Engine::PauseAudio(int soundHandle) {
	soundManager_.PauseWave(static_cast<uint32_t>(soundHandle));
}

void Engine::ResumeAudio(int soundHandle) {
	soundManager_.ResumeWave(static_cast<uint32_t>(soundHandle));
}


void Engine::SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity) {
	LightManager::GetInstance()->SetDirectionalLight(
		color,
		direction,
		intensity);
}

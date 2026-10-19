#include"Engine.h"
#include "Base/WinApp.h"
#include "Base/ExceptionHandler.h"
#include "Graphics/SrvManager.h"
#include "Graphics/TextureManager.h"
#include "ImGui/ImguiManager.h"
#include "3D/Primitive/Triangle.h" 
#include"3D/Primitive/Sphere.h"
#include"Graphics/DebugLayer.h"
#include "2D/SpriteBatcher.h"
#include "3D/Model/Object3DManager.h"
#include <filesystem>
#include <cstdlib>

// ─── staticメンバ変数の実体定義(追加分) ───
SoundManager Engine::soundManager_;

Triangle* Engine::defaultTriangle_ = nullptr;
Sphere* Engine::defaultSphere_ = nullptr;

std::unique_ptr<ImguiManager> Engine::imguiManager_ = nullptr;

//=====================================================
//初期化処理
void Engine::Initialize(const wchar_t* title) {
	SetExceptionHandler();
	[[maybe_unused]] HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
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
	DirectXCommon::GetInstance()->Initialize(WinApp::GetInstance()->GetHwnd());

	// SRVヒープの管理(DirectXCommonの後、TextureManagerやImGuiの前に初期化する)
	SrvManager::GetInstance()->Initialize();

	TextureManager::GetInstance()->Initialize(
		DirectXCommon::GetInstance()->GetDevice().Get(),
		DirectXCommon::GetInstance()->GetUploadCommandList().Get());

	/*=====================
	 2.5 入力初期化  
	======================*/
	Input::Initialize(WinApp::GetInstance());

	/*=====================
	 3. 初期化
	======================*/
	// 4. エンジン内部で「描画用インスタンス」を1個だけ作って使い回す！
	PipelineManager::GetInstance()->Initialize(DirectXCommon::GetInstance()->GetDevice().Get());
	//全体共有ライト
	LightManager::GetInstance()->Initialize();


	//White1x1を制作&保存しておく　これ以上前にモデルを作成してはならない!!
	TextureManager::GetInstance()->CreateWhiteTexture1x1();

	defaultTriangle_ = new Triangle();
	defaultTriangle_->SetTexture(TextureManager::GetInstance()->GetWhiteTextureSRVHandle());

	defaultSphere_ = new Sphere();
	defaultSphere_->SetTexture(TextureManager::GetInstance()->GetWhiteTextureSRVHandle());

	Sprite::StaticInitialize();

	LineDrawer::GetInstance()->Initialize();

	// 同じモデルの大量描画(インスタンシング)用
	ModelBatcher::GetInstance()->Initialize();

	ParticleManager::GetInstance()->Initialize();

	//サウンド管理を初期化
	soundManager_.Initialize();

	// 6. ImGuiの初期化をエンジンに隠蔽！
	imguiManager_ = std::make_unique<ImguiManager>();
	imguiManager_->Initialize(WinApp::GetInstance(), DirectXCommon::GetInstance());

	// 時間管理の基準時間を記録する(初期化に時間がかかったあとの、ループ直前に記録したい)
	TimeManager::Initialize();
	Random::Initialize();

}


//======================================================
//終了処理
void Engine::Finalize() {
	// 終了処理


	if (imguiManager_) {
		imguiManager_->Finalize();
		imguiManager_.reset();
	}

	delete defaultSphere_;
	delete defaultTriangle_;

	ParticleManager::Terminate();
	Object3DManager::Terminate();
	SpriteBatcher::Terminate();
	ModelBatcher::Terminate();
	ModelManager::Terminate();
	LineDrawer::Terminate();
	Sprite::StaticTerminate();

	CameraManager::Terminate();
	LightManager::Terminate();
	PipelineManager::Terminate();

	TextureManager::Terminate();
	SrvManager::Terminate(); // DirectXCommonより先に解放する

	DirectXCommon::Terminate();
	WinApp::GetInstance()->TerminateWindow();  // ウィンドウを閉じる
	WinApp::Terminate();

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

	//1/60秒経つまで待ち、deltaTimeを確定する
	TimeManager::Update();

	//入力情報の更新
	Input::Update();

	//描画処理前
	DirectXCommon::GetInstance()->PreDraw();

	// SRVヒープをセットする(1フレームに1回)
	SrvManager::GetInstance()->PreDraw();

	PipelineManager::GetInstance()->ResetBoundState(); //フレーム頭でバインド状態をリセット

	LineDrawer::GetInstance()->Reset();
	ModelBatcher::GetInstance()->Reset(); //貯めた注文と、書き込み用バッファの使用量をリセット
	SpriteBatcher::GetInstance()->Reset(); //貯めたスプライトの注文をリセット
	//フレーム開始時に自動でImGuiの受付も始める
	imguiManager_->Begin();
}

//=============================================
//フレーム終了処理
void Engine::EndFrame() {

	Object3DManager::GetInstance()->SubmitAll(); // 作られたObject3Dを、全部「描いてほしい」と登録する
	ModelBatcher::GetInstance()->Flush();     // 3Dを描く

	ParticleManager::GetInstance()->Update(TimeManager::GetUnscaledDeltaTime());
	ParticleManager::GetInstance()->Draw();

	SpriteBatcher::GetInstance()->Flush();    // 2Dを、3Dのあとに描く(必ず、手前に出る)
	LineDrawer::GetInstance()->Draw();

	// ImGuiの描画(PostDrawより前。画面がまだ描ける状態のうちに行う)
	imguiManager_->End();   // 表示データをまとめる(ImGui::Render)
	imguiManager_->Draw();  // GPUへの描画コマンドを積む

	// DirectX描画終了
	DirectXCommon::GetInstance()->PostDraw();
}

//===============================================
//描画処理
int Engine::LoadTexture(const std::string& filePath) {
	// GPUへの転送と一時リソースの片付けはTextureManager側で完結する
	uint32_t handle = TextureManager::GetInstance()->Load(filePath);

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
// どれも、SoundManager(Engineが内部に持っている)への、取り次ぎだけを行う。
// ハンドルは、外にはint、中ではuint32_tなので、ここで型を変換している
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

#include"Engine.h"
#include "Dump/ExceptionHandler.h"
#include "DirectX/TextureManager/TextureManager.h"
#include "externals/imgui/ImguiManager.h"
#include "DirectX/Triangle/Triangle.h" 
#include "DirectX/Sprite/Sprite.h" 
#include"DirectX/Sphere/Sphere.h"
#include <filesystem>

void Engine::Initialize(const wchar_t* title) {
	SetExceptionHandler();
	CoInitializeEx(0, COINIT_MULTITHREADED);
	std::filesystem::create_directory("logs");

	/*=====================
	 1. ウィンドウ初期化
	======================*/
	winApp_ = new WinApp();
	winApp_->Initialize(title);

	/*=====================
	 2. DirectX初期化
	======================*/
	dXCommon_ = new DirectXCommon();
	dXCommon_->Initializer(winApp_->GetHwnd());

	/*=====================
	 2.5 入力初期化   ← ここがスライドの「DirectX初期化処理の末尾」に対応
	======================*/
	inputManager_ = new InputManager(winApp_->GetHwnd());
	inputManager_->Initialize();

	/*=====================
	 3. DXC初期化
	======================*/
	dxcManager_ = new DXCManager();

	// 4. エンジン内部で「描画用インスタンス」を1個だけ作って使い回す！
	pipelineManager_.Initialize(dXCommon_->GetDevice().Get(), dxcManager_);

	defaultTriangle_ = new Triangle(dXCommon_->GetDevice().Get());
	defaultSprite_ = new Sprite(dXCommon_->GetDevice().Get());
	defaultSphere_ = new Sphere(dXCommon_->GetDevice().Get());

	//サウンド管理を初期化
	soundManager_.Initialize();

	// 6. ImGuiの初期化をエンジンに隠蔽！
#ifdef USE_IMGUI
	InitializeImGui(
		winApp_->GetHwnd(),
		dXCommon_->GetDevice().Get(),
		2,
		DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
		dXCommon_->GetSrvDescriptorHeap().Get()
	);
#endif
}

void Engine::Finalize() {

	// 終了処理
#ifdef USE_IMGUI
	FinalizeImGui();
#endif

	delete defaultSphere_;
	delete defaultSprite_;
	delete defaultTriangle_;
	delete inputManager_;
	delete dxcManager_;
	delete dXCommon_;
	delete winApp_;

	// COMの終了処理
	CoUninitialize();
}

bool Engine::ProcessMessage() {
	return winApp_->ProcessMessage();
}


void Engine::BeginFrame() {
	triangleIndex_ = 0;
	spriteIndex_ = 0;
	sphereIndex_ = 0;
	objDrawIndices_.clear();

	//入力情報の更新
	inputManager_->Update();

	//描画処理前
	dXCommon_->PreDraw();

	pipelineManager_.ResetBoundState(); //フレーム頭でバインド状態をリセット

	//フレーム開始時に自動でImGuiの受付も始める
#ifdef USE_IMGUI
	FrameStartImGui();
#endif
}

void Engine::EndFrame() {

	// 画面を切り替える直前に、溜まったImGuiのコマンドをレンダリングする
#ifdef USE_IMGUI
	ImGui::Render();
#endif

	// DirectX描画終了
	dXCommon_->PostDraw();
}

int Engine::LoadTexture(const std::string& filePath) {
	// 1. 画像ファイルを読み込む
	uint32_t handle = dXCommon_->GetTextureManager()->Load(filePath);

	// 2. 読み込み用のコマンドを即座にGPUに送って実行する（元々mainにあった処理）
	dXCommon_->ExecuteCommandList();

	// 3. 読み込みに使った一時的なゴミ（中間リソース）を綺麗に片付ける
	dXCommon_->GetTextureManager()->ReleaseIntermediateResources();

	return static_cast<int>(handle);
}

// ---- 般的なDraw関数関連 ----
void Engine::DrawTriangle(
	const Transform& transform, const Transform& cameraTransform, const Transform& uvTransform, const Vector4& color, int textureHandle) {

	//PSOとrootsignaterの設定
	pipelineManager_.Bind(dXCommon_->GetCommandList().Get(), PipelineKind::Object3D);
	// スプライトにテクスチャハンドルを渡す
	D3D12_GPU_DESCRIPTOR_HANDLE handle = dXCommon_->GetTextureManager()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
	defaultTriangle_->SetTexture(handle);
	//更新して描画
	defaultTriangle_->Update(transform, cameraTransform, uvTransform, triangleIndex_);
	defaultTriangle_->Draw(dXCommon_->GetCommandList().Get(), color, triangleIndex_);
	triangleIndex_++;
}

void Engine::DrawSprite(
	const Transform& transform, const Transform& uvTransform, const Vector4& color, int textureHandle) {

	//PSOとrootsignaterの設定
	pipelineManager_.Bind(dXCommon_->GetCommandList().Get(), PipelineKind::Sprite);
	// スプライトにテクスチャハンドルを渡す
	D3D12_GPU_DESCRIPTOR_HANDLE handle = dXCommon_->GetTextureManager()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
	defaultSprite_->SetTextureHandle(handle);
	//更新して描画
	defaultSprite_->Update(transform, uvTransform, spriteIndex_);
	defaultSprite_->Draw(dXCommon_->GetCommandList().Get(), color, spriteIndex_);
	spriteIndex_++;

}

void Engine::DrawSphere(
	const Transform& transform, const Transform& cameraTransform, const Transform& uvTransform, const Vector4& color, int textureHandle) {

	//PSOとrootsignaterの設定
	pipelineManager_.Bind(dXCommon_->GetCommandList().Get(), PipelineKind::Object3D);
	// スプライトにテクスチャハンドルを渡す
	D3D12_GPU_DESCRIPTOR_HANDLE handle = dXCommon_->GetTextureManager()->GetSRVHandle(static_cast<uint32_t>(textureHandle));
	defaultSphere_->SetTextureHandle(handle);
	//更新して描画
	defaultSphere_->Update(transform, cameraTransform, uvTransform, sphereIndex_);
	defaultSphere_->Draw(dXCommon_->GetCommandList().Get(), color, sphereIndex_);
	sphereIndex_++;

}

// ---- 3Dモデル関連 ----
ObjModel* Engine::LoadObj(const std::string& directoryPath, const std::string& filename) {
	ObjModel* model = new ObjModel(dXCommon_->GetDevice().Get(), directoryPath, filename);

	// テクスチャを自動で読み込み、モデルごとにハンドルを保持しておく
	uint32_t handle = dXCommon_->GetTextureManager()->Load(model->GetTextureName());
	dXCommon_->ExecuteCommandList();
	dXCommon_->GetTextureManager()->ReleaseIntermediateResources();

	objTextureHandles_[model] = static_cast<int>(handle);

	return model;
}

void Engine::DrawObj(ObjModel* model, const Transform& transform, const Transform& cameraTransform, const Vector4& color) {
	pipelineManager_.Bind(dXCommon_->GetCommandList().Get(), PipelineKind::Object3D);

	int index = objDrawIndices_[model]++;
	int textureHandle = objTextureHandles_[model];
	model->SetTextureHandle(dXCommon_->GetTextureManager()->GetSRVHandle(static_cast<uint32_t>(textureHandle)));
	model->Draw(dXCommon_->GetCommandList().Get(), transform, cameraTransform, color, index);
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

// ---- キーボード関連 ----
bool Engine::IsKeyDown(BYTE keyNumber) const {
	return inputManager_->IsKeyDown(keyNumber);
}

bool Engine::IsKeyUp(BYTE keyNumber) const {
	return inputManager_->IsKeyUp(keyNumber);
}

bool Engine::IsKeyTrigger(BYTE keyNumber) const {
	return inputManager_->IsKeyTrigger(keyNumber);
}

bool Engine::IsKeyRelease(BYTE keyNumber) const {
	return inputManager_->IsKeyRelease(keyNumber);
}

// ---- ゲームパッド関連(ボタン) ----
bool Engine::IsPadButtonDown(WORD button) const {
	return inputManager_->IsPadButtonDown(button);
}
bool Engine::IsPadButtonTrigger(WORD button) const {
	return inputManager_->IsPadButtonTrigger(button);
}
bool Engine::IsPadButtonRelease(WORD button) const {
	return inputManager_->IsPadButtonRelease(button);
}

// ---- ゲームパッド関連(トリガー: uint8_t → BYTEに変換) ----
bool Engine::IsLeftTriggerDown(uint8_t threshold) const {
	return inputManager_->IsLeftTriggerDown(static_cast<BYTE>(threshold));
}
bool Engine::IsRightTriggerDown(uint8_t threshold) const {
	return inputManager_->IsRightTriggerDown(static_cast<BYTE>(threshold));
}
BYTE Engine::GetLeftTriggerValue() const {
	return inputManager_->GetLeftTriggerValue();
}
BYTE Engine::GetRightTriggerValue() const {
	return inputManager_->GetRightTriggerValue();
}

// ---- ゲームパッド関連(スティック: uint16_t → SHORTに変換) ----
float Engine::GetLeftStickX(uint16_t deadZone) const {
	return inputManager_->GetLeftStickX(static_cast<SHORT>(deadZone));
}
float Engine::GetLeftStickY(uint16_t deadZone) const {
	return inputManager_->GetLeftStickY(static_cast<SHORT>(deadZone));
}
float Engine::GetRightStickX(uint16_t deadZone) const {
	return inputManager_->GetRightStickX(static_cast<SHORT>(deadZone));
}
float Engine::GetRightStickY(uint16_t deadZone) const {
	return inputManager_->GetRightStickY(static_cast<SHORT>(deadZone));
}

void Engine::SetDirectionalLight(const Vector4& color, const Vector3& direction, float intensity) {
	defaultTriangle_->SetDirectionalLight(color, direction, intensity);
	defaultSphere_->SetDirectionalLight(color, direction, intensity);
}

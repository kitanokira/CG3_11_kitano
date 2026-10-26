#pragma once
#include <Engine.h>

// このアプリ(ゲーム側)の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
// メンバのunique_ptrなどは、Engine::Finalizeより前に自動で解放される。
class TestGame : public Game {
public:
	// 最初に1回だけ: 読み込みと生成
	void Start() override;

	// 毎フレーム: 更新
	void Update() override;

	// 毎フレーム: 描画の登録
	void Draw() override;

private:

#ifdef USE_IMGUI
	void DrawImGui();

	static void DrawEmitterImGui(const char* label, ParticleEmitter& emitter);
#endif

	/*==========
	変数の宣言
	===========*/

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity_ = 1.0f;

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;

	// サウンド(SoundManager::Loadでもらったハンドル。Startで読み込んでから使う)
	uint32_t seHandle_ = 0;     // 効果音の確認用(wav)
	uint32_t bgmHandle_ = 0;    // BGMの確認用(mp3)
	float soundVolume_ = 0.3f;  // 確認用の音量(いきなり大きな音が鳴らないように、小さめにしておく)

	int blendMode3DIndex_ = kBlendModeNormal;
	int blendMode2DIndex_ = kBlendModeNormal;
	int blendModeParticleIndex_ = kBlendModeNormal;

	static constexpr const char* kBlendModeNames[] = {
	  "None",
	  "Normal",
	  "Add",
	  "Subtract",
	  "Multiply",
	  "Screen",
	};

	ParticleEmitter circleEmitter_{ "circle", Transform{ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ -3.0f,0.0f,0.0f } }, 3, 0.5f };
	ParticleEmitter ballEmitter_{ "ball",   Transform{ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 3.0f,0.0f,0.0f } }, 3, 0.5f };

};

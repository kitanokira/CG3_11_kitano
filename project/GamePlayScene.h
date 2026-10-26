#pragma once
#include <Engine.h>

// ゲームプレイシーン(アプリ側)。BaseSceneを継承した、具体的な(Concrete)クラス。
// ゲーム固有の処理とデータは、TestGameからここへ移した。
class GamePlayScene : public BaseScene {
public:
	// 最初に1回だけ: 読み込みと生成
	void Initialize() override;

	// 終了処理(今は、特別な後始末はない。メンバは、デストラクタで自動的に解放される)
	void Finalize() override;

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

	// サウンド(SoundManager::Loadでもらったハンドル。Initializeで読み込んでから使う)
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

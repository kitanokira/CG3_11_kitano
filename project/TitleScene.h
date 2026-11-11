#pragma once
#include <Engine.h>
#include<memory>

// タイトルシーン(アプリ側)。ENTERキーで、GamePlaySceneへ移る
// 今は、鏡面反射(Phong / Blinn-Phong)の確認用に、モンスターボールの球を表示している
class TitleScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
#ifdef USE_IMGUI
	void DrawImGui();
#endif

	// ── 鏡面反射のデモ──
	Camera camera_;
	DebugCamera debugCamera_;          // 原点の周りを回れるカメラ(Spaceで切り替え。反射の確認用)
	bool isDebugCameraActive_ = false;
	WorldTransform sphereTransform_;   // 球の位置・大きさ・回転
	Material sphereMaterial_;          // 球の色・Shininess・SpecularColor・LightingMode
	int sphereTextureHandle_ = -1;     // monsterBall.png

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { -1.0f, -1.0f, 1.0f };   // 右上手前から当たる向き(光が進む向き)
	float   lightIntensity_ = 1.0f;

	Water water_;   // 水(専用のWaterパイプラインで描く。モデルは好きな物を渡せる)

	// ── 空(専用のSkyパイプラインで、一番奥に描く)──
	Skysphere skysphere_;

	// ── RenderTexture のデモ(別のカメラから見た絵を、画像に描いて、画面の隅に出す)──
	Object3D suzanne_;                    // 画面にも、rt_ にも映るモデル(Object3D は、RenderTexture にも、自動で描かれる)
	RenderTexture rt_;                    // 描き先の画像
	Camera rtCamera_;                     // rt_ に描くカメラ(SetTargetTexture して登録すると、毎フレーム自動で描かれる)
	std::unique_ptr<Sprite> rtSprite_;    // 画面の隅に、rt_ を表示する
	bool sphereUsesRT_ = false;           // true なら、球の表面に rt_ を貼る(「3Dに貼る」の確認)
};

#include "TitleScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void TitleScene::Initialize() {
	// カメラ(GamePlaySceneと同じ位置)。このシーンが消えるとき、デストラクタが登録を解除する
	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	CameraManager::GetInstance()->Register("main", &camera_);

	// 球(原点に置く。半径1 × 拡大1。大きさはImGuiのScaleで変えられる)
	sphereTransform_.Initialize();
	sphereTransform_.scale_ = { 1.0f, 1.0f, 1.0f };
	sphereMaterial_.Initialize();
	sphereTextureHandle_ = Engine::LoadTexture(GetEngineResourcePath("3D/monsterBall.png"));

	// 空(画像は Engine/Resources/2D/sky_background.png)
	skysphere_.SetTexture(static_cast<uint32_t>(Engine::LoadTexture(GetEngineResourcePath("2D/sky_background.png"))));
}

void TitleScene::Update() {
	// ENTERキーで、ゲームプレイシーンを予約する(名前だけ渡す。切り替えは、次のUpdateの頭)
	if (Input::IsKeyTrigger(DIK_RETURN)) {
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}

	camera_.Update();
	sphereTransform_.TransferMatrix();   // 行列をGPUへ送る(毎フレーム必要)

	// ライト(directionは「光が進む向き」。正規化して渡す)
	Engine::SetDirectionalLight(lightColor_, Normalize(lightDirection_), lightIntensity_);

#ifdef USE_IMGUI
	DrawImGui();
#endif
}

void TitleScene::Draw() {
	// 空を最初に描く(あとで描く物は、空の手前に重なる)
	skysphere_.Draw(camera_);

	// 球を描く(Object3D用のパイプライン = 鏡面反射入りのシェーダーで描かれる)
	Engine::DrawSphere(sphereTransform_, camera_, &sphereMaterial_, sphereTextureHandle_);
}

#ifdef USE_IMGUI
void TitleScene::DrawImGui() {
	ImGui::Begin("Specular Demo");

	ImGui::Text("ENTER: GamePlayScene");

	// カメラの向き(空の見え方の確認用。上を向くと濃い青、横を向くと雲が回る)
	if (ImGui::CollapsingHeader("Camera (Sky check)", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::SliderAngle("Pitch (X)", &camera_.transform_.rotate.x, -89.0f, 89.0f);
		ImGui::SliderAngle("Yaw (Y)", &camera_.transform_.rotate.y, -180.0f, 180.0f);
	}

	// 球(回転させると、ハイライトが動かない=光とカメラの関係で決まることが分かる)
	if (ImGui::CollapsingHeader("Sphere", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::DragFloat3("Translate", &sphereTransform_.translation_.x, 0.01f);
		ImGui::DragFloat3("Scale", &sphereTransform_.scale_.x, 0.01f, 0.1f, 10.0f);
		ImGui::SliderAngle("RotateY", &sphereTransform_.rotation_.y);
	}

	// ライト
	if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::ColorEdit4("LightColor", &lightColor_.x);
		ImGui::DragFloat3("LightDirection", &lightDirection_.x, 0.01f, -1.0f, 1.0f);
		ImGui::SliderFloat("Intensity", &lightIntensity_, 0.0f, 10.0f);
	}

	// Material(Shininess / SpecularColor / Lighting の切り替えが出る)
	sphereMaterial_.DrawImGui("Sphere Material");

	ImGui::End();
}
#endif

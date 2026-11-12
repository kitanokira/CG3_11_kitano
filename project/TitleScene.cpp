#include "TitleScene.h"
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void TitleScene::Initialize() {
	// カメラ(GamePlaySceneと同じ位置)。このシーンが消えるとき、デストラクタが登録を解除する
	camera_.Initialize();
	camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
	CameraManager::GetInstance()->Register("main", &camera_);

	// デバッグカメラ(Initializeしてから登録する。右ドラッグで回り、ホイールで近づく)
	debugCamera_.Initialize();
	CameraManager::GetInstance()->Register("debug", &debugCamera_.GetCamera());

	// 球(原点に置く。半径1 × 拡大1。大きさはImGuiのScaleで変えられる)
	sphereTransform_.Initialize();
	sphereTransform_.scale_ = { 1.0f, 1.0f, 1.0f };
	sphereMaterial_.Initialize();
	sphereTextureHandle_ = Engine::LoadTexture(GetEngineResourcePath("3D/monsterBall.png"));

	// 水(好きなモデルを渡せる。transform.Initializeは、Waterのコンストラクタが済ませている)
	water_.SetModel(ModelManager::LoadModel(GetEngineResourcePath("3D/plane.obj")));
	water_.transform.scale_ = { 50.0f, 50.0f, 50.0f };
	water_.transform.rotation_.x = 1.5707963f;               // 寝かせる
	water_.transform.translation_ = { 0.0f, -1.5f, 0.0f };    // 球の少し下
	water_.params.color = ColorCodeToVector4(0x2060A0FF);     // 0xRRGGBBAA。水っぽい青(ImGuiで変えられる)
	water_.params.reflectivity = 0.04f;                       // 水の F0
	// 法線マップ(波の模様)。色ではなく数値の画像なので、sRGBにしない(false)
	water_.SetNormalMap(static_cast<uint32_t>(
		Engine::LoadTexture(GetEngineResourcePath("2D/water_normal.png"), false)));
	water_.EnableReflection();   // 平面反射を使う(モデルも映る)。呼ばなければ、空だけが映る

	// 空(画像は Engine/Resources/2D/sky_background.png)
	const int skyTexture = Engine::LoadTexture(GetEngineResourcePath("2D/sky_sphere.png"));
	skysphere_.SetTexture(static_cast<uint32_t>(skyTexture));
	Engine::SetEnvironmentMap(skyTexture);     // 同じ画像を、反射にも使う
	sphereMaterial_.SetReflectivity(0.5f);     // 確認用: 球に、半分、空を映す(ImGuiで変えられる)

	// RenderTexture のデモ(画面と同じ縦横比 16:9。Initialize は1回だけ)
	rt_.Initialize(640, 360, { 0.1f, 0.25f, 0.5f, 1.0f });
	rtCamera_.Initialize();
	rtCamera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-6.0f } };   // メインより、球に近い
	rtCamera_.SetTargetTexture(&rt_);                    // 描き先を rt_ に(縦横比も、画像に合わせる)
	CameraManager::GetInstance()->Register("rt", &rtCamera_);   // 登録すると、RenderSystem が毎フレーム rt_ に描く(画面のカメラにはならない)

	// 球の横に、モデルを置く(画面にも小窓にも映る)。向きは、カメラのほうへ(手前を向かせる)
	suzanne_.SetModel(ModelManager::LoadModel(GetEngineResourcePath("3D/suzanne.obj")));
	suzanne_.transform.Initialize();
	suzanne_.transform.translation_ = { -2.5f, 0.0f, 0.0f };   // 右側のImGuiの窓に隠れない位置(水への映り込みを確認するため)
	//suzanne_.transform.rotation_.y = 3.1415927f;
	rtSprite_ = Sprite::Create(rt_.GetTextureHandle(), { 16.0f, 16.0f });   // 左上に置く
	rtSprite_->SetSize({ 320.0f, 180.0f });             // 画像の半分の大きさで表示
}

void TitleScene::Update() {
	// ENTERキーで、ゲームプレイシーンを予約する(名前だけ渡す。切り替えは、次のUpdateの頭)
	if (Input::IsKeyTrigger(DIK_RETURN)) {
		SceneManager::GetInstance()->ChangeScene("GAMEPLAY");
	}

#ifdef USE_IMGUI
	// Spaceで、メインカメラとデバッグカメラを切り替える(GamePlaySceneと同じ)
	if (Input::IsKeyTrigger(DIK_SPACE)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
		CameraManager::GetInstance()->SetActiveCamera(isDebugCameraActive_ ? "debug" : "main");
	}
#endif
	if (isDebugCameraActive_) {
		debugCamera_.Update();   // 入力を受けて動き、自分の定数バッファへ転送する
	}
	else {
		camera_.Update();
	}
	sphereTransform_.TransferMatrix();   // 行列をGPUへ送る(毎フレーム必要)
	water_.Update();                     // 水の行列と値をGPUへ送る
	rtCamera_.Update();                  // rt_ 用のカメラの行列を、GPUへ送る

	// ライト(directionは「光が進む向き」。正規化して渡す)
	Engine::SetDirectionalLight(lightColor_, Normalize(lightDirection_), lightIntensity_);

#ifdef USE_IMGUI
	DrawImGui();
#endif
}

void TitleScene::Draw() {
	// 今、使っているカメラ(メインかデバッグか)で描く
	const Camera& camera = *CameraManager::GetInstance()->GetActiveCamera();

	// 空・水・Object3D は、RenderSystem が(EndFrame で)自動で描く
	// rt_ には、rtCamera_ から見た絵が、画面より先に、自動で描かれる(ここでは何もしない)

	// 球を描く(Object3D用のパイプライン = 鏡面反射入りのシェーダーで描かれる)
	// チェックが入っていれば、rt_ を貼る(rt_ は EndFrame で描かれるので、映るのは、1フレーム前の絵)
	const int sphereTexture = sphereUsesRT_ ? static_cast<int>(rt_.GetTextureHandle()) : sphereTextureHandle_;
	Engine::DrawSphere(sphereTransform_, camera, &sphereMaterial_, sphereTexture);

	// 画面の隅の小窓(EndFrame で描かれる)
	rtSprite_->Draw();
}

#ifdef USE_IMGUI
void TitleScene::DrawImGui() {
	ImGui::Begin("Specular Demo");

	ImGui::Text("ENTER: GamePlayScene");

	// カメラの向き(空の見え方の確認用。上を向くと濃い青、横を向くと雲が回る)
	if (ImGui::CollapsingHeader("Camera (Sky check)", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("Active: %s (Space to switch)", isDebugCameraActive_ ? "debug" : "main");
		ImGui::Text("Debug: right-drag = rotate, wheel = zoom");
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

	water_.DrawImGui("Water");

	// suzanne(水に映る物。水面の下へ沈めて、映り方を確かめられる)
	if (ImGui::CollapsingHeader("Suzanne", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::DragFloat3("Suzanne Translate", &suzanne_.transform.translation_.x, 0.01f);
	}

	// RenderTexture のデモ
	if (ImGui::CollapsingHeader("RenderTexture", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Checkbox("Show RenderTexture on sphere", &sphereUsesRT_);
		// レイヤーの確認: 外すと、小窓(rt_)から水が消える(メイン画面の水は、消えない)
		bool rtDrawsWater = rtCamera_.IsLayerVisible(Layer::Water);
		if (ImGui::Checkbox("RT Camera: draw Water", &rtDrawsWater)) {
			if (rtDrawsWater) {
				rtCamera_.ShowLayer(Layer::Water);
			}
			else {
				rtCamera_.HideLayer(Layer::Water);
			}
		}
		ImGui::DragFloat3("RT Camera Position", &rtCamera_.transform_.translate.x, 0.05f);
		ImGui::SliderAngle("RT Camera Pitch (X)", &rtCamera_.transform_.rotate.x, -89.0f, 89.0f);
		ImGui::SliderAngle("RT Camera Yaw (Y)", &rtCamera_.transform_.rotate.y, -180.0f, 180.0f);
	}

	ImGui::End();
}
#endif

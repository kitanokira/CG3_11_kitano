#include<Windows.h>
#include<Engine.h>
#include "3D/Model/Object3DManager.h"
#include <memory>
#include <imgui/imgui.h>


// このアプリ(ゲーム側)の中身。
// 初期化・メインループ・終了処理は Engine::Run が持つので、ここには書かない。
// メンバのunique_ptrなどは、Engine::Finalizeより前に自動で解放される。
//
// 動作確認の内容:
//   1. Object3D(自動登録・自動描画・半透明)
//   2. 親子関係(左: 親の回転に、腕 → 手がついてくる。切り離し・親の破棄も試せる)
//   3. 当たり判定(下: 動かせる図形と、4つの的との判定。当たると枠が赤くなる)
class MyGame : public Game {
public:
	// 最初に1回だけ: 読み込みと生成
	void Start() override {
		int uvChecker = Engine::LoadTexture(GetEngineResourcePath("2D/uvChecker.png"));

		particleTexture_ = uvChecker;            // 追加

		sprite_.reset(Sprite::Create(uvChecker, { 125, 125 }));

		// モデルの持ち主はModelManager(同じパスなら、読み直さずに同じモデルが返る)
		fanceModel_ = ModelManager::LoadModel(GetEngineResourcePath("3D/suzanne.obj"));
		fanceTransform_.Initialize();
		fanceTransform_.scale_ = { 0.5f, 0.5f, 0.5f };
		fanceTransform_.translation_ = { 0.0f, 3.0f, 0.0f };

		// ── Object3D(作るだけで自動で描かれる)のテスト用 ──
		// Materialなし → モデル自身のMaterialで描かれる(不透明)
		testObject_ = std::make_unique<Object3D>(fanceModel_);
		testObject_->transform.scale_ = { 0.5f, 0.5f, 0.5f };
		testObject_->transform.translation_ = { -2.0f, 3.0f, 0.0f };

		// 固有Materialあり → αを変えるだけで、自動で半透明になる
		fadeObject_ = std::make_unique<Object3D>(fanceModel_);
		fadeObject_->transform.scale_ = { 0.5f, 0.5f, 0.5f };
		fadeObject_->transform.translation_ = { 2.0f, 3.0f, 0.0f };
		fadeObject_->CreateOwnMaterial().SetColor({ 1.0f, 0.5f, 0.5f, 1.0f });

		// ── 親子関係のテスト用 ──
		// 親は、モデルを持たない(UnityのEmpty GameObject)。見えないが、回転すると腕と手がついてくる
		parentObject_ = std::make_unique<Object3D>();
		parentObject_->transform.translation_ = kParentPosition;

		// 腕は、親から見た位置(ローカル座標)を指定する
		armObject_ = std::make_unique<Object3D>(fanceModel_);
		armObject_->SetParent(parentObject_.get());
		armObject_->transform.scale_ = { 0.4f, 0.4f, 0.4f };
		armObject_->transform.translation_ = kArmLocalPosition;
		armObject_->CreateOwnMaterial().SetColor({ 0.4f, 0.8f, 1.0f, 1.0f });

		// 手は、腕の子(孫)。腕の拡大率(0.4倍)も受け継ぐ
		handObject_ = std::make_unique<Object3D>(fanceModel_);
		handObject_->SetParent(armObject_.get());
		handObject_->transform.scale_ = { 0.8f, 0.8f, 0.8f };
		handObject_->transform.translation_ = { 2.5f, 0.0f, 0.0f };
		handObject_->CreateOwnMaterial().SetColor({ 1.0f, 1.0f, 0.4f, 1.0f });

		// ── 当たり判定のテスト用 ──
		// 動かせる図形(矢印キーで動かす)。球・AABB・OBBのどれかを選んで試す
		moverObject_ = std::make_unique<Object3D>(fanceModel_);
		moverObject_->transform.scale_ = { 0.3f, 0.3f, 0.3f };
		moverObject_->transform.translation_ = { 0.0f, -1.0f, 0.0f };

		// 回り続けるOBBの的。モデルは持たず、枠線だけで見る
		obbObject_ = std::make_unique<Object3D>();
		obbObject_->transform.translation_ = kTargetOBBPosition;

		camera_.Initialize();
		ModelBatcher::GetInstance()->SetCamera(&camera_);   // 描画で使うカメラ(最初に1回だけ)
		camera_.transform_ = { { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,0.0f,-12.0f } };
		activeCameraWorldPosition_ = camera_.transform_.translate;

		particleSystem_.Initialize();
		LineDrawer::GetInstance()->SetCamera(&camera_); // LineDrawerにカメラをセット(最初に1回だけ)

		sound_ = Engine::LoadSound(GetEngineResourcePath("sanpo.wav"));
	}

	// 毎フレーム: 更新
	void Update() override {
		Engine::PlayAudio(sound_, true, 0.1f, 1.0f);

		const float deltaTime = TimeManager::GetUnscaledDeltaTime();

		/*==================================
		　　　　　更新処理
		===================================*/
		// Object3D: 値を変えるだけでよい(行列の転送も、描画の登録も、エンジンが自動で行う)
		testObject_->transform.rotation_.y += 0.02f;
		if (fadeAuto_) {
			fadeAlpha_ -= deltaTime * 0.5f;
			if (fadeAlpha_ < 0.0f) {
				fadeAlpha_ = 1.0f;
			}
		}
		fadeObject_->GetMaterial()->SetColor({ 1.0f, 0.5f, 0.5f, fadeAlpha_ });

		// WorldTransformの更新(Object3Dではない、直接描くモデル用。自分で呼ぶ)
		fanceTransform_.TransferMatrix();

		UpdateHierarchyTest(deltaTime);
		UpdateMover(deltaTime);

		// 的のOBBを回し続ける(回転した箱でも正しく判定できるかを見る)
		if (obbAutoSpin_) {
			obbObject_->transform.rotation_.y += deltaTime * 0.7f;
			obbObject_->transform.rotation_.z += deltaTime * 0.4f;
		}

#ifdef USE_IMGUI
		//デバックカメラ
		if (Input::IsKeyTrigger(DIK_SPACE)) {
			isDebugCameraActive_ = !isDebugCameraActive_;
		}
#endif

		if (isDebugCameraActive_) {
			debugCamera_.Update();

			// デバッグカメラの行列だけをcameraにコピーする
			camera_.matView = debugCamera_.GetCamera().matView;
			camera_.matProjection = debugCamera_.GetCamera().matProjection;
			camera_.TransferMatrix();

			activeCameraWorldPosition_ = debugCamera_.GetCamera().GetWorldPosition();

		}
		else {
			camera_.Update(); // ImGuiで直接camera.transform_をいじる
		}

		// 当たり判定は、全員を動かし終わったあとで行う(GetWorldPositionなどは、その場で最新の値を計算する)
		UpdateCollision();

		//ライト
		Engine::SetDirectionalLight(lightColor_, Normalize(lightDirection_), lightIntensity_);

#ifdef USE_IMGUI
		DrawImGui();
#endif
	}

	// 毎フレーム: 描画の登録
	void Draw() override {
		/*==================================
		　　　　　描画処理
		===================================*/
		if (showSprite_)  sprite_->Draw();
		if (showPlane_)   fanceModel_->Draw(fanceTransform_, camera_);
		particleSystem_.Draw(camera_, particleTexture_);
	}

private:
	// ── 親子関係のテスト ──
	void UpdateHierarchyTest(float deltaTime) {
		// 親が回ると、腕と手が、親を中心に回る(親が壊れたあとは、何もしない)
		if (parentObject_ != nullptr && parentAutoSpin_) {
			parentObject_->transform.rotation_.y += deltaTime * 0.8f;
		}
		armObject_->transform.rotation_.z += deltaTime * 1.5f; // 腕自身も回す(手は、腕の回転にもついてくる)

		// 「matWorld_を読む前に、UpdateTransforms()を呼ぶか」の違いを見るための準備
		// 呼ぶと、今のフレームの値になる。呼ばないと、前のフレームの値(EndFrameで更新されるため)
		if (callUpdateTransformsFirst_) {
			Object3DManager::GetInstance()->UpdateTransforms();
		}
	}

	// ── 動かせる図形(矢印キー: 上下左右、Q/E: 奥と手前) ──
	void UpdateMover(float deltaTime) {
		const float speed = 3.0f * deltaTime;
		Vector3& position = moverObject_->transform.translation_;
		if (Input::IsKeyDown(DIK_LEFT))  position.x -= speed;
		if (Input::IsKeyDown(DIK_RIGHT)) position.x += speed;
		if (Input::IsKeyDown(DIK_UP))    position.y += speed;
		if (Input::IsKeyDown(DIK_DOWN))  position.y -= speed;
		if (Input::IsKeyDown(DIK_Q))     position.z += speed;
		if (Input::IsKeyDown(DIK_E))     position.z -= speed;
	}

	// 動かせる図形を、4つの的と判定して、枠線を登録する
	// Shapeは、Collision::Sphere / AABB / OBB のどれか(どの組み合わせでも、同じ書き方で判定できる)
	template <class Shape>
	void TestMover(const Shape& mover, const Collision::Sphere& targetSphere, const Collision::AABB& targetAABB,
		const Collision::OBB& targetOBB, const Collision::Sphere& handSphere) {
		hitSphere_ = Collision::IsCollision(mover, targetSphere);
		hitAABB_ = Collision::IsCollision(mover, targetAABB);
		hitOBB_ = Collision::IsCollision(mover, targetOBB);
		hitHand_ = Collision::IsCollision(mover, handSphere);

		const bool anyHit = hitSphere_ || hitAABB_ || hitOBB_ || hitHand_;
		Collision::DrawDebug(mover, anyHit ? kMoverHitColor : kMoverColor);
	}

	// ── 当たり判定のテスト ──
	void UpdateCollision() {
		// 的(動かない・勝手に動く物)
		const Collision::Sphere targetSphere{ kTargetSpherePosition, targetSphereRadius_ };
		const Collision::AABB targetAABB{ kTargetAABBPosition - targetAABBHalfSize_, kTargetAABBPosition + targetAABBHalfSize_ };
		// OBBは、Object3Dのワールド行列から作る(回転と拡大が、自動で箱に反映される)
		const Collision::OBB targetOBB = Collision::MakeOBB(
			obbObject_->transform.CalcWorldMatrix(), { 0.0f, 0.0f, 0.0f }, targetOBBHalfSize_);
		// 手(孫)のワールド座標は、親と腕の回転・拡大を全部含んだ位置になる
		const Collision::Sphere handSphere{ handObject_->GetWorldPosition(), handRadius_ };

		// 動かせる図形(Object3Dの位置・回転から作る)
		const Vector3 moverPosition = moverObject_->GetWorldPosition();
		switch (moverShape_) {
		case 0:
			TestMover(Collision::Sphere{ moverPosition, moverRadius_ }, targetSphere, targetAABB, targetOBB, handSphere);
			break;
		case 1:
			TestMover(Collision::AABB{ moverPosition - moverHalfSize_, moverPosition + moverHalfSize_ },
				targetSphere, targetAABB, targetOBB, handSphere);
			break;
		default:
			TestMover(Collision::MakeOBB(moverObject_->transform.CalcWorldMatrix(), { 0.0f, 0.0f, 0.0f }, moverHalfSize_),
				targetSphere, targetAABB, targetOBB, handSphere);
			break;
		}

		// 的の枠線(当たっていれば赤、外れていれば緑)
		Collision::DrawDebug(targetSphere, hitSphere_ ? kHitColor : kNormalColor);
		Collision::DrawDebug(targetAABB, hitAABB_ ? kHitColor : kNormalColor);
		Collision::DrawDebug(targetOBB, hitOBB_ ? kHitColor : kNormalColor);
		Collision::DrawDebug(handSphere, hitHand_ ? kHitColor : kNormalColor);
	}

#ifdef USE_IMGUI
	// 当たり/外れを色つきで表示する
	static void HitText(const char* name, bool hit) {
		const ImVec4 color = hit ? ImVec4(1.0f, 0.3f, 0.3f, 1.0f) : ImVec4(0.3f, 1.0f, 0.3f, 1.0f);
		ImGui::TextColored(color, "%s: %s", name, hit ? "HIT" : "-");
	}

	void DrawImGui() {
		// ── メインウィンドウ(カメラ・ライト・表示ON/OFF一覧) ──
		ImGui::Begin("Scene Control_Engine");

		if (ImGui::CollapsingHeader("Time", ImGuiTreeNodeFlags_DefaultOpen)) {
			// ImGuiが数フレーム分で平均したFPS(60付近で安定していればOK)
			ImGui::Text("FPS (average): %.1f", ImGui::GetIO().Framerate);
			// TimeManagerが測った直近1フレームのFPSとdeltaTime
			ImGui::Text("FPS (this frame): %.1f", 1.0f / TimeManager::GetUnscaledDeltaTime());
			ImGui::Text("DeltaTime: %.3f ms", TimeManager::GetUnscaledDeltaTime() * 1000.0f);
		}

		if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::DragFloat3("CameraTranslate", &camera_.transform_.translate.x, 0.01f, -100.0f, 100.0f);
			ImGui::SliderAngle("CameraRotateX", &camera_.transform_.rotate.x);
			ImGui::SliderAngle("CameraRotateY", &camera_.transform_.rotate.y);
			ImGui::SliderAngle("CameraRotateZ", &camera_.transform_.rotate.z);
		}

		if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::ColorEdit4("LightColor", &lightColor_.x);
			ImGui::DragFloat3("LightDirection", &lightDirection_.x, 0.01f, -1.0f, 1.0f);
			ImGui::SliderFloat("Intensity", &lightIntensity_, 0.0f, 10.0f);
		}

		if (ImGui::CollapsingHeader("Texture switching", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Sphere", &showPlane_);
			ImGui::Checkbox("Sprite", &showSprite_);

		}

		if (ImGui::CollapsingHeader("Object3D Test", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Show Opaque Object", &testObject_->isVisible);
			ImGui::Checkbox("Show Fade Object", &fadeObject_->isVisible);
			ImGui::SliderFloat("Fade Alpha", &fadeAlpha_, 0.0f, 1.0f); // 1.0未満の間、自動で半透明になる
			ImGui::Checkbox("Auto Fade", &fadeAuto_);
		}

		if (ImGui::CollapsingHeader("Parent / Child Test", ImGuiTreeNodeFlags_DefaultOpen)) {
			DrawHierarchyImGui();
		}

		if (ImGui::CollapsingHeader("Collision Test", ImGuiTreeNodeFlags_DefaultOpen)) {
			DrawCollisionImGui();
		}

		if (ImGui::CollapsingHeader("BlendMode", ImGuiTreeNodeFlags_DefaultOpen)) {
			if (ImGui::Combo("3D BlendMode", &blendMode3DIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode3D(static_cast<BlendMode>(blendMode3DIndex_));
			}
			if (ImGui::Combo("2D BlendMode", &blendMode2DIndex_, kBlendModeNames, kCountOfBlendMode)) {
				SetBlendMode2D(static_cast<BlendMode>(blendMode2DIndex_));
			}
		}

		ImGui::End();

		// ── シーンごとのウィンドウ(タブで切り替え) ──
		ImGui::Begin("Scene Inspector");

		if (ImGui::BeginTabBar("SceneTabs")) {

			if (ImGui::BeginTabItem("Fance")) {
				fanceModel_->DrawImGui(fanceTransform_, "MultiMaterial");
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Sprite")) {
				sprite_->DrawImGui("Sprite");
				ImGui::EndTabItem();
			}


			ImGui::EndTabBar();
		}

		ImGui::End();
	}

	void DrawHierarchyImGui() {
		// 親(Empty)が、まだ生きているか
		if (parentObject_ != nullptr) {
			ImGui::Checkbox("Parent Auto Spin", &parentAutoSpin_);
			ImGui::DragFloat3("Parent Translation", &parentObject_->transform.translation_.x, 0.01f);
			ImGui::DragFloat3("Parent Rotation", &parentObject_->transform.rotation_.x, 0.01f);
		}
		else {
			ImGui::TextDisabled("Parent was destroyed (Arm is now a root object)");
		}

		// 腕のtranslation_は「親から見た位置」。親がいなくなると、ワールド座標と同じ意味になる
		ImGui::DragFloat3("Arm Local Translation", &armObject_->transform.translation_.x, 0.01f);
		ImGui::DragFloat3("Hand Local Translation", &handObject_->transform.translation_.x, 0.01f);

		// 切り離しと、つなぎ直し
		if (ImGui::Button("Detach Arm (naive)")) {
			// ローカルの値が、そのままワールド座標になるので、原点のほうへジャンプする
			armObject_->SetParent(nullptr);
		}
		ImGui::SameLine();
		if (ImGui::Button("Detach Arm (keep world pos)")) {
			// 切り離す前に、ワールド座標を取っておく → 見た目の位置を保てる
			const Vector3 world = armObject_->GetWorldPosition();
			armObject_->SetParent(nullptr);
			armObject_->transform.translation_ = world;
		}
		if (parentObject_ != nullptr) {
			if (ImGui::Button("Attach Arm to Parent")) {
				armObject_->SetParent(parentObject_.get());
				armObject_->transform.translation_ = kArmLocalPosition;
			}
			ImGui::SameLine();
			if (ImGui::Button("Destroy Parent")) {
				// 親を壊しても、子(腕)は自動で親なしに戻る(ダングリングポインタにならない)
				parentObject_.reset();
			}
		}

		// 「matWorld_」と「GetWorldPosition()」の違い
		ImGui::Separator();
		ImGui::Checkbox("Call UpdateTransforms() before reading", &callUpdateTransformsFirst_);
		const WorldTransform& handTransform = handObject_->transform;
		const Vector3 handMatWorld = { handTransform.matWorld_.m[3][0], handTransform.matWorld_.m[3][1], handTransform.matWorld_.m[3][2] };
		const Vector3 handLatest = handObject_->GetWorldPosition();
		ImGui::Text("Hand matWorld_ : (%.3f, %.3f, %.3f)", handMatWorld.x, handMatWorld.y, handMatWorld.z);
		ImGui::Text("Hand GetWorldPosition(): (%.3f, %.3f, %.3f)", handLatest.x, handLatest.y, handLatest.z);
		ImGui::Text("Difference: %.5f  (matWorld_ is one frame old unless the box above is ON)", Length(handLatest - handMatWorld));
	}

	void DrawCollisionImGui() {
		ImGui::TextWrapped("Arrow keys: move X/Y,  Q/E: move Z   (Space: debug camera)");

		static const char* const kShapeNames[] = { "Sphere", "AABB", "OBB" };
		ImGui::Combo("Mover Shape", &moverShape_, kShapeNames, IM_ARRAYSIZE(kShapeNames));
		ImGui::DragFloat3("Mover Translation", &moverObject_->transform.translation_.x, 0.01f);
		ImGui::DragFloat3("Mover Rotation (OBB only)", &moverObject_->transform.rotation_.x, 0.01f);
		ImGui::DragFloat("Mover Radius (Sphere)", &moverRadius_, 0.01f, 0.1f, 3.0f);
		ImGui::DragFloat3("Mover HalfSize (AABB/OBB)", &moverHalfSize_.x, 0.01f, 0.1f, 3.0f);

		ImGui::Separator();
		ImGui::Checkbox("OBB Target Auto Spin", &obbAutoSpin_);
		ImGui::DragFloat3("OBB Target Rotation", &obbObject_->transform.rotation_.x, 0.01f);
		ImGui::DragFloat3("OBB Target HalfSize", &targetOBBHalfSize_.x, 0.01f, 0.1f, 3.0f);
		ImGui::DragFloat3("AABB Target HalfSize", &targetAABBHalfSize_.x, 0.01f, 0.1f, 3.0f);
		ImGui::DragFloat("Sphere Target Radius", &targetSphereRadius_, 0.01f, 0.1f, 3.0f);
		ImGui::DragFloat("Hand Sphere Radius", &handRadius_, 0.01f, 0.1f, 3.0f);

		ImGui::Separator();
		HitText("Target Sphere", hitSphere_);
		HitText("Target AABB", hitAABB_);
		HitText("Target OBB (rotating)", hitOBB_);
		HitText("Hand (grandchild)", hitHand_);
	}
#endif

	/*==========
	変数の宣言
	===========*/
	std::unique_ptr<Sprite> sprite_;
	bool showSprite_ = true;

	// 直接Drawするモデル
	ObjModel* fanceModel_ = nullptr;   // 借りているだけ(持ち主はModelManager。deleteしない)
	WorldTransform fanceTransform_;
	bool showPlane_ = true;

	// ── Object3D(自動登録・自動描画)のテスト用 ──
	// モデルの持ち主はModelManager(Engine::Finalizeまで生きる)なので、Object3Dより先に壊れる心配はない
	std::unique_ptr<Object3D> testObject_;   // 不透明(Materialなし)
	std::unique_ptr<Object3D> fadeObject_;   // 固有Materialあり(αで半透明)
	float fadeAlpha_ = 1.0f;
	bool fadeAuto_ = false;

	// ── 親子関係のテスト用(親 → 腕 → 手) ──
	static constexpr Vector3 kParentPosition = { -5.0f, 0.5f, 0.0f };
	static constexpr Vector3 kArmLocalPosition = { 1.5f, 0.0f, 0.0f };
	std::unique_ptr<Object3D> parentObject_;   // モデルなし(Empty)
	std::unique_ptr<Object3D> armObject_;      // 親の子
	std::unique_ptr<Object3D> handObject_;     // 腕の子(孫)
	bool parentAutoSpin_ = true;
	bool callUpdateTransformsFirst_ = false;

	// ── 当たり判定のテスト用 ──
	static constexpr uint32_t kNormalColor = 0x00ff00ff;     // 緑: 外れ
	static constexpr uint32_t kHitColor = 0xff0000ff;        // 赤: 当たり
	static constexpr uint32_t kMoverColor = 0x00ffffff;      // 水色: 動かせる図形
	static constexpr uint32_t kMoverHitColor = 0xffff00ff;   // 黄: 動かせる図形(どれかに当たり中)

	static constexpr Vector3 kTargetAABBPosition = { -3.0f, -2.5f, 0.0f };
	static constexpr Vector3 kTargetSpherePosition = { 0.0f, -2.5f, 0.0f };
	static constexpr Vector3 kTargetOBBPosition = { 3.0f, -2.5f, 0.0f };

	std::unique_ptr<Object3D> moverObject_;   // 動かせる図形の位置・回転
	std::unique_ptr<Object3D> obbObject_;     // 的のOBBの位置・回転(モデルなし)
	int moverShape_ = 0;                      // 0: 球 1: AABB 2: OBB
	float moverRadius_ = 0.6f;
	Vector3 moverHalfSize_ = { 0.5f, 0.5f, 0.5f };
	float targetSphereRadius_ = 0.8f;
	Vector3 targetAABBHalfSize_ = { 0.8f, 0.8f, 0.8f };
	Vector3 targetOBBHalfSize_ = { 1.0f, 0.5f, 0.8f };
	float handRadius_ = 0.5f;
	bool obbAutoSpin_ = true;
	bool hitSphere_ = false;
	bool hitAABB_ = false;
	bool hitOBB_ = false;
	bool hitHand_ = false;

	Vector4 lightColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	Vector3 lightDirection_ = { 0.0f, -1.0f, 0.0f };
	float   lightIntensity_ = 1.0f;

	Camera camera_;
	DebugCamera debugCamera_;
	bool isDebugCameraActive_ = false;
	Vector3 activeCameraWorldPosition_{};

	int blendMode3DIndex_ = kBlendModeNormal;
	int blendMode2DIndex_ = kBlendModeNormal;

	static constexpr const char* kBlendModeNames[] = {
	  "None",
	  "Normal",
	  "Add",
	  "Subtract",
	  "Multiply",
	  "Screen",
	};

	int sound_ = 0;

	ParticleSystem particleSystem_;
	int particleTexture_ = -1;
};


//Windowsアプリでエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// 初期化・メインループ・終了処理は、全部エンジンにまかせる
	Engine::Run<MyGame>(L"CG2");

	return 0;
}

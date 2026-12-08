#include "SeaStage.h"
#include "../Player/PlayerConfig.h"
#include "../Util/GameAssets.h"
#include <cmath>
#include <numbers>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

void SeaStage::Initialize(Camera* camera, const SeaStageSettings& settings) {
	using namespace SeaStageConfig;

	// ── カメラ ──
	// - 水面の近くから、+Z(奥)を向き、少しだけ下を見る
	// - X の回転がプラス = 下を向く(FollowCamera と同じ)
	// - 下を向く角度が小さいので、水平線は、画面の真ん中より少し上(ロゴの後ろ)に来る
	camera_ = camera;
	camera_->SetTranslate(settings.cameraPosition);
	camera_->SetRotate({ settings.cameraPitch, 0.0f, 0.0f });
	camera_->SetFovY(kCameraFovY);
	camera_->SetFarClip(kCameraFarClip);
	camera_->Update();

	// ── 海(見た目の値は、ゲーム中の GamePlayScene::InitializeStage と同じ) ──
	// - 板のモデルは ±1 の大きさなので、拡大率 = 中心から端までの長さ
	// - 立っている板を、90度倒して、水平にする。水面の高さは y = 0
	water_.SetModel(GameAssets::GetModel(ModelId::WaterPlane));
	water_.transform.scale_ = { kWaterHalfSize, kWaterHalfSize, kWaterHalfSize };
	water_.transform.rotation_.x = std::numbers::pi_v<float> / 2.0f;
	water_.transform.translation_ = { 0.0f, 0.0f, 0.0f };
	water_.params.color = ColorCodeToVector4(0x01224CFF);   // 0xRRGGBBAA。水っぽい青
	water_.params.reflectivity = 0.676f;
	water_.params.normalStrength = 0.852f;
	water_.params.tiling = 0.1f;
	water_.params.flowSpeed = 0.05f;
	water_.params.reflectionDistortion = 0.08f;
	water_.SetNormalMap(GameAssets::GetTexture(TextureId::WaterNormal));

	// 平面反射: 空・太陽・船が、水面に映る
	// - カメラが低く、水面をななめに見るので、見下ろしのゲーム中より、映り込みがよく見える
	water_.EnableReflection();

	// ── 空。同じ画像を、水面への映り込み(環境マップ)にも使う ──
	// - 画像は場面ごとに選ぶ(例: ゲームオーバーは夕焼け)
	const uint32_t skyTexture = GameAssets::GetTexture(settings.skyTexture);
	skysphere_.SetTexture(skyTexture);
	Engine::SetEnvironmentMap(static_cast<int>(skyTexture));   // この関数は int を受け取る

	// ── ライト ──
	// - タイトルは最初のシーンなので、ここで決めておく(ゲーム中は GamePlayScene が毎フレーム決める)
	Engine::SetDirectionalLight({ 1.0f, 1.0f, 1.0f, 1.0f }, Normalize(kLightDirection), 1.0f);

	// ── 船 ──
	// - 親: 置く場所と向きだけ
	// - 子(船): 大きさ。ゆれは Update で毎フレーム入れる
	// - 孫(大砲): ゲーム中と同じ、船の上の位置。船の大きさの倍率は、親から自動でかかる
	boatRoot_.transform.translation_ = settings.boatPosition;
	boatRoot_.transform.rotation_.y = settings.boatYaw;
	boatSailSpeed_ = settings.boatSailSpeed;
	boatPitch_ = settings.boatPitch;
	boatSinkDepth_ = settings.boatSinkDepth;

	boat_.SetModel(GameAssets::GetModel(ModelId::Boat));
	boat_.SetParent(&boatRoot_);
	boat_.transform.scale_ = { kBoatScale, kBoatScale, kBoatScale };

	cannon_.SetModel(GameAssets::GetModel(ModelId::Cannon));
	cannon_.SetParent(&boat_);
	cannon_.transform.translation_ = PlayerConfig::kCannonOffset;

	// ── 太陽 ──
	// - 泡の球(半径 1)を大きくして使う
	// - 泡の .mtl は半透明(d 0.35)なので、自分専用の Material を作り、不透明な黄色に塗り直す
	// - ライトの影響を受けないようにする(LightingMode::None)。受けると、光の当たらない側が暗くなり、光っているように見えない
	sun_.SetModel(GameAssets::GetModel(ModelId::Bubble));
	sun_.transform.translation_ = settings.sunPosition;
	sun_.transform.scale_ = { kSunRadius, kSunRadius, kSunRadius };
	Material& sunMaterial = sun_.CreateOwnMaterial();
	sunMaterial.SetColor(kSunColor);
	sunMaterial.SetLightingMode(LightingMode::None);
}

void SeaStage::Update(float deltaTime) {
	using namespace SeaStageConfig;

	time_ += deltaTime;

	// 船のゆれ
	// - sin は -1 ～ 1 を行き来するので、× 幅 で、-幅 ～ +幅 を行き来する(例: 上下は -0.1 ～ +0.1)
	// - 上下は boat_ に入れる(boatRoot_ の位置は、下の「進む」だけが動かす)
	// - 船の前は +Z なので、Z の回転 = 左右の傾き、X の回転 = 前後の傾き(親の向きから見た軸で回る)
	// - 沈める深さと前後の傾き(場面の値)を真ん中にして、ゆらす(例: 傾き 0.785、幅 0.03 → 0.755 ～ 0.815 を行き来する)
	boat_.transform.translation_.y = -boatSinkDepth_ + std::sin(time_ * kBobSpeed) * kBobHeight;
	boat_.transform.rotation_.z = std::sin(time_ * kRollSpeed) * kRollAngle;
	boat_.transform.rotation_.x = boatPitch_ + std::sin(time_ * kPitchSpeed) * kPitchAngle;

	// 船を前へ進める
	// - 船の前の向き = (sin(向き), 0, cos(向き))。例: 向き 0 → (0, 0, 1) = 奥、向き 1.57 → (1, 0, 0) = 右
	// - 進む量 = 前の向き × 速さ × 経過秒(例: 速さ 2、1フレーム 0.016秒 → 0.032 だけ進む)
	// - 速さ 0(タイトル)なら、進む量も 0 なので、その場に浮いたまま
	const float yaw = boatRoot_.transform.rotation_.y;
	boatRoot_.transform.translation_.x += std::sin(yaw) * boatSailSpeed_ * deltaTime;
	boatRoot_.transform.translation_.z += std::cos(yaw) * boatSailSpeed_ * deltaTime;

	// 水の行列と値を、GPU へ送る(波のアニメーションも、ここで進む)
	water_.Update();

	// カメラの行列を、GPU へ送る
	// - カメラは動かさないが、ImGui でいじったときに、すぐ見た目に出るように、毎フレーム送る
	camera_->Update();
}

#ifdef USE_IMGUI
void SeaStage::DrawImGui() {
	if (ImGui::TreeNode("Stage")) {
		ImGui::DragFloat3("Camera Position", &camera_->transform_.translate.x, 0.1f);
		ImGui::DragFloat("Camera Pitch", &camera_->transform_.rotate.x, 0.005f);
		ImGui::DragFloat3("Boat Position", &boatRoot_.transform.translation_.x, 0.1f);
		ImGui::DragFloat("Boat Yaw", &boatRoot_.transform.rotation_.y, 0.01f);
		ImGui::DragFloat3("Sun Position", &sun_.transform.translation_.x, 1.0f);
		ImGui::TreePop();
	}
}
#endif

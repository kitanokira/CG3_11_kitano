#include "MeteoriteManager.h"
#include <algorithm>
#include <cmath>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

namespace {
	// 度 → ラジアン
	constexpr float kDegToRad = 3.14159265f / 180.0f;
}

void MeteoriteManager::Initialize(ObjModel* model) {
	model_ = model;

	// 共有の Material(隕石に登録する前に、Initialize しておく)
	material_.Initialize();
	ApplyColor();

	// 隕石を、最大数だけ作っておく(出現のたびに作ったり壊したりしない)
	meteorites_.clear();
	for (uint32_t i = 0; i < settings.maxCount; ++i) {
		AddMeteorite();
	}
	spawnTimer_ = 0.0f;
}

Meteorite* MeteoriteManager::AddMeteorite() {
	auto meteorite = std::make_unique<Meteorite>(model_);
	meteorite->SetMaterial(&material_);
	Meteorite* result = meteorite.get();
	meteorites_.push_back(std::move(meteorite));
	return result;
}

void MeteoriteManager::Update(float deltaTime) {
	// 間隔が来たら、1体出す(空きがなければ、出さずに待つ = 次のフレームにまた試す)
	spawnTimer_ += deltaTime;
	if (settings.spawnInterval <= spawnTimer_) {
		if (SpawnOne()) {
			spawnTimer_ -= settings.spawnInterval;
			// 間隔を小さくしたときなどに、たまった時間で一度にたくさん出ないようにする
			spawnTimer_ = (std::min)(spawnTimer_, settings.spawnInterval);
		}
	}

	// 出す粒の数(毎フレーム渡すので、ImGuiの変更が、飛んでいる最中の隕石にもすぐ効く)
	Meteorite::EmitCounts counts;
	counts.trailPerFrame = settings.trailCountPerFrame;
	counts.splashDrop = settings.splashDropCount;
	counts.splashMist = settings.splashMistCount;

	// 全部の隕石を動かす(大きさの変更も、飛んでいる最中の隕石にすぐ効く)
	for (const auto& meteorite : meteorites_) {
		meteorite->SetScale(settings.scale);
		meteorite->Update(deltaTime, counts);
	}
}

bool MeteoriteManager::SpawnOne() {
	if (settings.maxCount <= CountActive()) {
		return false;   // 同時に出せる数に達している
	}

	// 空いている隕石を探す。なければ(maxCount を増やしたとき)、新しく作る
	Meteorite* target = nullptr;
	for (const auto& meteorite : meteorites_) {
		if (!meteorite->IsActive()) {
			target = meteorite.get();
			break;
		}
	}
	if (target == nullptr) {
		target = AddMeteorite();
	}

	// ① 着地点を、着地範囲(地面の大きさ − 端の余白)の中から決める(y = 0)
	const Vector2 range = GetLandingRange();
	const Vector3 landing = {
		Random::Range(-range.x, range.x),
		0.0f,
		Random::Range(-range.y, range.y),
	};

	// ② 傾きと方位を決める(ばらつきを足しても、傾きは 0〜kMaxTiltDeg に収める = 必ず下へ向かう)
	const float tiltDeg = std::clamp(settings.tiltDeg + Random::Range(-settings.tiltRandomDeg, settings.tiltRandomDeg), 0.0f, kMaxTiltDeg);
	const float yawDeg = settings.yawDeg + Random::Range(-settings.yawRandomDeg, settings.yawRandomDeg);
	const float tilt = tiltDeg * kDegToRad;
	const float yaw = yawDeg * kDegToRad;

	// 向き(長さ1)。y は -cos(傾き) なので、傾きが90度未満なら、必ずマイナス(下向き)
	const Vector3 direction = {
		std::sin(tilt) * std::cos(yaw),
		-std::cos(tilt),
		std::sin(tilt) * std::sin(yaw),
	};

	// ③ 出現位置 = 着地点から、向きを逆にたどって、高さ spawnHeight まで戻った点
	//    (向きに沿って distance 進むと、y は cos(傾き) × distance 下がる → distance = 高さ ÷ cos(傾き))
	const float distance = settings.spawnHeight / std::cos(tilt);
	const Vector3 spawnPosition = landing - direction * distance;

	// ④ 速度 = 向き × 速さ
	const float speed = Random::Range(settings.speedMin, settings.speedMax);
	target->Spawn(spawnPosition, direction * speed);
	return true;
}

uint32_t MeteoriteManager::CountActive() const {
	uint32_t count = 0;
	for (const auto& meteorite : meteorites_) {
		if (meteorite->IsActive()) {
			++count;
		}
	}
	return count;
}

void MeteoriteManager::ApplyColor() {
	material_.SetColor(settings.color);
}

Vector2 MeteoriteManager::GetLandingRange() const {
	// 余白が地面より大きいときは、0(真ん中にだけ落ちる)
	return {
		(std::max)(groundHalfSize_.x - settings.edgeMargin, 0.0f),
		(std::max)(groundHalfSize_.y - settings.edgeMargin, 0.0f),
	};
}

void MeteoriteManager::DrawImGui() {
#ifdef USE_IMGUI
	if (!ImGui::CollapsingHeader("Meteorites", ImGuiTreeNodeFlags_DefaultOpen)) {
		return;
	}

	ImGui::Text("Active: %u / %u (pool: %zu)", CountActive(), settings.maxCount, meteorites_.size());

	// 出現
	int maxCount = static_cast<int>(settings.maxCount);
	if (ImGui::SliderInt("Max Count", &maxCount, 1, 100)) {
		settings.maxCount = static_cast<uint32_t>(maxCount);
	}
	ImGui::DragFloat("Spawn Interval (s)", &settings.spawnInterval, 0.01f, 0.02f, 10.0f);
	ImGui::DragFloat("Spawn Height", &settings.spawnHeight, 0.1f, 1.0f, 200.0f);
	ImGui::DragFloat("Edge Margin (m)", &settings.edgeMargin, 0.1f, 0.0f, 100.0f);
	const Vector2 range = GetLandingRange();
	ImGui::Text("Landing Range: +-%.1f, +-%.1f (ground +-%.1f, +-%.1f)", range.x, range.y, groundHalfSize_.x, groundHalfSize_.y);

	// 向き
	ImGui::SliderFloat("Tilt (deg)", &settings.tiltDeg, 0.0f, kMaxTiltDeg);
	ImGui::SliderFloat("Tilt Random (+-deg)", &settings.tiltRandomDeg, 0.0f, kMaxTiltDeg);
	ImGui::SliderFloat("Yaw (deg)", &settings.yawDeg, -180.0f, 180.0f);
	ImGui::SliderFloat("Yaw Random (+-deg)", &settings.yawRandomDeg, 0.0f, 180.0f);

	// 速さ・見た目
	ImGui::DragFloatRange2("Speed (min/max)", &settings.speedMin, &settings.speedMax, 0.1f, 0.1f, 200.0f);
	ImGui::DragFloat("Scale", &settings.scale, 0.01f, 0.05f, 10.0f);
	int trailCount = static_cast<int>(settings.trailCountPerFrame);
	if (ImGui::SliderInt("Trail Count / Frame", &trailCount, 0, 20)) {
		settings.trailCountPerFrame = static_cast<uint32_t>(trailCount);
	}
	int splashDrop = static_cast<int>(settings.splashDropCount);
	if (ImGui::SliderInt("Splash Drops", &splashDrop, 0, 200)) {
		settings.splashDropCount = static_cast<uint32_t>(splashDrop);
	}
	int splashMist = static_cast<int>(settings.splashMistCount);
	if (ImGui::SliderInt("Splash Mist", &splashMist, 0, 50)) {
		settings.splashMistCount = static_cast<uint32_t>(splashMist);
	}
	if (ImGui::ColorEdit4("Color", &settings.color.x)) {
		ApplyColor();   // 変えたときだけ、Material へ送る
	}
#endif
}

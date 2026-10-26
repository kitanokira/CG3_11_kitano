#include "AppleRain.h"
#include "../Asset/GameResources.h"
#include <cmath>

namespace {
	// ----- カメラ(TitleScene のカメラと、同じ値にしておく) -----
	//   ・kCameraZ : カメラの z の位置(TitleScene で z = -12 にしている)
	//   ・kFovY    : カメラの縦の視野の角度(ラジアン。Camera の初期値 0.45)
	//   ・kAspect  : 画面の縦横比(横 1280 ÷ 縦 720)
	constexpr float kCameraZ = -12.0f;
	constexpr float kFovY = 0.45f;
	constexpr float kAspect = 1280.0f / 720.0f;

	// ----- リンゴの数 -----
	//   ・kDropCount : 同時に、画面にいるリンゴの数
	constexpr int kDropCount = 15;

	// ----- 奥行き(リンゴの z の位置) -----
	//   ・kDepthMin / kDepthMax : 手前(カメラに近い)〜奥(遠い)の範囲
	//   ・遠いほど、画面で小さく見えるので、奥行き感が出る
	constexpr float kDepthMin = -3.0f;
	constexpr float kDepthMax = 10.0f;

	// ----- 動き -----
	//   ・kSpeedMin / kSpeedMax : 落ちる速さの範囲(のんびり降らせる)
	//   ・kSpinMax              : 回る速さの上限(軸ごとに、-kSpinMax ~ +kSpinMax)
	constexpr float kSpeedMin = 1.5f;
	constexpr float kSpeedMax = 3.5f;
	constexpr float kSpinMax = 2.0f;

	// ----- 大きさ -----
	//   ・kBaseScale : ゲームと同じ大きさ(モデルの半径 0.75 を、半径 0.5 にする倍率。0.5 ÷ 0.75)
	//   ・kScaleMin / kScaleMax : 大きさのばらつき(kBaseScale に掛ける)
	constexpr float kBaseScale = 0.5f / 0.75f;
	constexpr float kScaleMin = 0.8f;
	constexpr float kScaleMax = 1.3f;

	// ----- 画面の外への余白 -----
	//   ・kMargin : 画面の端から、これだけ外で、出し入れする(端で、急に消えて見えないように)
	constexpr float kMargin = 1.0f;

	// ----- 種類の割合 -----
	//0.0~1.0f残りは、腐ったリンゴ
	constexpr float kNormalRate = 0.8f;
	constexpr float kGoldenRate = 0.1f;
}

void AppleRain::Initialize() {
	normalModel_ = GameResources::GetModel(ModelID::NormalApple);
	rottenModel_ = GameResources::GetModel(ModelID::RottenApple);
	goldenModel_ = GameResources::GetModel(ModelID::GoldenApple);

	// kDropCount 個ぶんの枠を作る(中身は、Respawn で決める)
	drops_.clear();
	drops_.resize(kDropCount);
	for (auto& drop : drops_) {
		drop.object = std::make_unique<Object3D>(normalModel_);
		Respawn(drop, true);   // 最初は、画面全体に、ばらけさせる
	}
}

void AppleRain::Update(float deltaTime) {
	for (auto& drop : drops_) {
		auto& transform = drop.object->transform;

		// 下へ落とす: 位置の y を、(速さ × 経過時間)だけ、減らす
		transform.translation_.y -= drop.fallSpeed * deltaTime;

		// 回す: 各軸の角度を、(回る速さ × 経過時間)だけ、増やす
		transform.rotation_.x += drop.spinSpeed.x * deltaTime;
		transform.rotation_.y += drop.spinSpeed.y * deltaTime;
		transform.rotation_.z += drop.spinSpeed.z * deltaTime;

		// 画面の下の端より、下まで落ちたら、上へ戻して、また降らせる
		if (transform.translation_.y < drop.bottomY) {
			Respawn(drop, false);
		}
	}
}

void AppleRain::Respawn(Drop& drop, bool isInitial) {
	auto& transform = drop.object->transform;

	// 奥行き: リンゴの z の位置(kDepthMin ~ kDepthMax の、どこか)
	const float depth = RandomRange(kDepthMin, kDepthMax);

	// 画面の見える範囲(その奥行きでの、中心から端までの長さ)
	//   ・distance   : カメラから、リンゴまでの距離(カメラの z との差)
	//   ・halfHeight : 画面の上下の半分(距離 × tan(視野の角度 ÷ 2))
	//   ・halfWidth  : 画面の左右の半分(上下の半分 × 縦横比)
	const float distance = depth - kCameraZ;
	const float halfHeight = distance * std::tan(kFovY * 0.5f);
	const float halfWidth = halfHeight * kAspect;

	// 位置
	//   ・x    : 画面の左右の中の、どこか(奥行きごとに範囲が変わるので、どの奥行きでも、画面いっぱいに散らばる)
	//   ・topY : 画面の上の端の、少し外(ここから降ってくる)
	//   ・y    : 最初だけ、画面の中のどこか。2回目からは、topY(上から降る)
	const float x = RandomRange(-halfWidth, halfWidth);
	const float topY = halfHeight + kMargin;
	const float y = isInitial ? RandomRange(-topY, topY) : topY;
	transform.translation_ = { x, y, depth };

	// この奥行きでの、画面の下の端の、少し外(これより下に落ちたら、上へ戻す)
	drop.bottomY = -halfHeight - kMargin;

	// 大きさ: ゲームと同じ大きさ(kBaseScale)に、ばらつきを掛ける
	const float scale = kBaseScale * RandomRange(kScaleMin, kScaleMax);
	transform.scale_ = { scale, scale, scale };

	// 向き: ばらばらの向きから、回り始める
	transform.rotation_ = { RandomRange(0.0f, 6.28f), RandomRange(0.0f, 6.28f), RandomRange(0.0f, 6.28f) };

	// 速さ
	//   ・fallSpeed : 落ちる速さ(kSpeedMin ~ kSpeedMax)
	//   ・spinSpeed : 回る速さ(軸ごとに、-kSpinMax ~ +kSpinMax)
	drop.fallSpeed = RandomRange(kSpeedMin, kSpeedMax);
	drop.spinSpeed = { RandomRange(-kSpinMax, kSpinMax), RandomRange(-kSpinMax, kSpinMax), RandomRange(-kSpinMax, kSpinMax) };

	// 種類: 0.0 ~ 1.0 の乱数で、割合に応じて決める
	//   ・0.0 ~ kNormalRate                  : 通常
	//   ・kNormalRate ~ kNormalRate+kGoldenRate : 金
	//   ・それより上                           : 腐った
	const float roll = RandomRange(0.0f, 1.0f);
	if (roll < kNormalRate) {
		drop.object->SetModel(normalModel_);
	}
	else if (roll < kNormalRate + kGoldenRate) {
		drop.object->SetModel(goldenModel_);
	}
	else {
		drop.object->SetModel(rottenModel_);
	}
}

float AppleRain::RandomRange(float min, float max) {
	std::uniform_real_distribution<float> distribution(min, max);
	return distribution(random_);
}

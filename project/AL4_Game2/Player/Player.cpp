#include "Player.h"
#include "PlayerConfig.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include "../Util/GameSound.h"
#include <algorithm>
#include<cmath>
#include <numbers>

namespace {
	// マウスのボタン番号(Input::IsPressMouse などに渡す)
	constexpr int32_t kMouseLeft = 0;
	constexpr int32_t kMouseRight = 1;
	// current を target へ、最大 maxDelta だけ近づける(行き過ぎない)
	float MoveToward(float current, float target, float maxDelta) {
		if (current < target) {
			return (std::min)(current + maxDelta, target);
		}
		return (std::max)(current - maxDelta, target);
	}

	void CreateSplashesParticle() {
		using namespace PlayerConfig::Splashes;
		ParticleManager* particleManager = ParticleManager::GetInstance();
		particleManager->CreateParticleGroup(kParticleGroup, GetEngineResourcePath(kTexture), kMaxParticles);

		auto& settings = particleManager->GetSettings(kParticleGroup);
		settings.spawnRange = kSpawnRange;
		settings.useRadialVelocity = true;
		settings.radialSpeedMin = kRadialSpeedMin;
		settings.radialSpeedMax = kRadialSpeedMax;
		settings.velocityMin = { 0.0f,kUpSpeedMin,0.0f };// x・z は円形の計算で決まるので使われない
		settings.velocityMax = { 0.0f, kUpSpeedMax, 0.0f };
		settings.gravity = { 0.0f, kGravity, 0.0f };
		settings.lifeTimeMin = kLifeTimeMin;
		settings.lifeTimeMax = kLifeTimeMax;
		settings.startSize = kStartSize;
		settings.endSize = kEndSize;
		settings.useRandomColor = false;   // 下の色を使う
		settings.startColor = kStartColor;
		settings.endColor = kEndColor;
		settings.blendMode = kBlendModeNormal;
	}
}

void Player::Initialize(ObjModel* model, ObjModel* cannon) {
	root_.transform.translation_ = { 0.0f, 0.0f, 0.0f };

	// 船: root_ の子
	model_.SetModel(model);
	model_.SetParent(&root_);//本体座標を親

	// 大砲: 船の子
	cannon_.SetModel(cannon);
	cannon_.SetParent(&model_);//船モデルの親
	cannon_.transform.translation_ = PlayerConfig::kCannonOffset;
	hp_ = PlayerConfig::kMaxHp;

	//パーテぃクルの初期化
	wakeParticle_.Initialize();
}

void Player::Finalize() {
	wakeParticle_.Finalize();
}

void Player::Update(float deltaTime, const Vector3& aimPoint) {
	//速さ→向き→進む→傾き→狙い
	UpdateSpeed(deltaTime);
	const float turnInput = Turn(deltaTime);
	Move(deltaTime);
	UpdateTilt(deltaTime, turnInput);
	Aim(deltaTime, aimPoint);

	//水しぶきを出す
	wakeParticle_.Update(deltaTime,GetPosition(),forward_,speed_);

	// タイマーを進める(秒で管理する。フレーム数で数えると、FPSが変わったときに長さが変わってしまう)
	GameUtil::CountDown(bubbleFireTimer_, deltaTime);
	GameUtil::CountDown(invincibleTimer_, deltaTime);

	// 針のクールタイム
	// - 進める前は残りがあり、進めたら 0 になった = このフレームで、また撃てるようになった
	// - 音で知らせると、ゲージを見なくても、針がまた使えると分かる
	const bool wasNeedleCooling = needleCooldownTimer_ > 0.0f;
	GameUtil::CountDown(needleCooldownTimer_, deltaTime);
	if (wasNeedleCooling && needleCooldownTimer_ <= 0.0f) {
		GameSound::PlaySE(SoundId::SeNeedleReady);
	}

	// 無敵の間は、点滅させる(残り時間 × 回数 を整数にして、偶数のときだけ表示する)
	const bool isBlinkHidden = (static_cast<int>(invincibleTimer_ * PlayerConfig::kBlinkPerSecond) % 2) == 1;
	model_.isVisible = !isBlinkHidden;
	cannon_.isVisible = !isBlinkHidden;
}

void Player::UpdateSpeed(float deltaTime) {

	// 前後の入力(前 = +1、後ろ = -1)
	float throttle = Input::GetLeftStickY();
	if (Input::IsKeyDown(DIK_W) || Input::IsKeyDown(DIK_UP)) {
		throttle += 1.0f;
	}
	if (Input::IsKeyDown(DIK_S) || Input::IsKeyDown(DIK_DOWN)) {
		throttle -= 1.0f;
	}
	throttle = std::clamp(throttle, -1.0f, 1.0f);

	float targetSpeed = 0.0f;           //何も押していない:止まる
	if (throttle > 0.0f) {
		targetSpeed = PlayerConfig::kMaxSpeed * throttle; //前進
	}
	else if (throttle < 0.0f) {
		targetSpeed = PlayerConfig::kReverseSpeed * throttle;//throttle がマイナスなので、targetSpeed もマイナス
	}

	// 目指す速さへ近づく速さ
	float rate = PlayerConfig::kDeceleration;//惰性で、ゆっくり
	if (speed_ * targetSpeed < 0.0f) {
		rate = PlayerConfig::kBrakeDeceleration;// 進んでいる向きと逆に入れた: ブレーキ
	}
	else if (std::abs(targetSpeed) > std::abs(speed_)) {
		rate = PlayerConfig::kAcceleration;                   // 同じ向きに、今より速くなる: 加速
	}

	speed_ = MoveToward(speed_, targetSpeed, rate * deltaTime);
}

float Player::Turn(float deltaTime) {

	float turnInput = Input::GetLeftStickX();
	if (Input::IsKeyDown(DIK_D) || Input::IsKeyDown(DIK_RIGHT)) {
		turnInput += 1.0f;
	}
	if (Input::IsKeyDown(DIK_A) || Input::IsKeyDown(DIK_LEFT)) {
		turnInput -= 1.0f;
	}
	turnInput = std::clamp(turnInput, -1.0f, 1.0f);

	yaw_ += turnInput * PlayerConfig::kTurnSpeed * deltaTime;
	forward_ = GameUtil::YawToDirection(yaw_);
	root_.transform.rotation_.y = yaw_;
	return turnInput;
}

void Player::Move(float deltaTime) {
	Vector3& position = root_.transform.translation_;

	position += forward_ * (speed_ * deltaTime);

	// 動ける範囲から、出ないようにする
	position.x = std::clamp(position.x, -FieldConfig::kHalfSize, FieldConfig::kHalfSize);
	position.z = std::clamp(position.z, -FieldConfig::kHalfSize, FieldConfig::kHalfSize);
}

void Player::UpdateTilt(float deltaTime, float turnInput) {
	// 目指す傾き: 曲がる側へ。速いほど大きく
	// rotation_.z がプラスだと右側が上がるので、右に曲がるとき(turnInput = +1)は、マイナスにする
	const float speedRate = std::abs(speed_) / PlayerConfig::kMaxSpeed;
	const float targetTilt = -turnInput * PlayerConfig::kMaxTilt * speedRate;

	// 目指す傾きへ、なめらかに近づける(1フレームで、残りの差の一部だけ進む)
	const float t = (std::min)(PlayerConfig::kTiltResponse * deltaTime, 1.0f);
	tilt_ += (targetTilt - tilt_) * t;

	model_.transform.rotation_.z = tilt_;
}

void Player::Aim(float deltaTime, const Vector3& aimPoint) {
	// 自分から、狙う点への向き(高さは無視する)
	const Vector3 toAim = GameUtil::Flatten(aimPoint - GetPosition());

	// 狙う点が、自分とほぼ同じ位置のときは、向きが決まらないので、目標は今の角度のまま
	float targetYaw = cannonYaw_;
	if (LengthSquared(toAim) >= 0.0001f) {

		// 世界から見た角度 → 船首から見た角度(船の角度を引く)
		// -π ～ +π に折り返す(折り返さないと、右に10度のつもりが -350度になり、clamp で反対の端に張り付く)
		const float worldYaw = GameUtil::DirectionToYaw(toAim);
		const float localYaw = GameUtil::WrapAngle(worldYaw - yaw_);

		//回せる範囲に制限する(範囲の外を狙ったときは、近いほうの端で止まる)
		targetYaw = std::clamp(localYaw, -PlayerConfig::kCannonMaxAngle, PlayerConfig::kCannonMaxAngle);
	}

	// 一気に向かず、決まった速さで回る(重さが出る。速さを大きくすれば、ほぼ一瞬で向く)
	cannonYaw_ = MoveToward(cannonYaw_, targetYaw, PlayerConfig::kCannonTurnSpeed * deltaTime);

	// 親子なので、船首から見た角度をそのまま入れるだけ
	cannon_.transform.rotation_.y = cannonYaw_;

	aimDirection_ = GameUtil::YawToDirection(yaw_ + cannonYaw_);

}


bool Player::TryFireBubble(bool canUseMouse) {
	const bool isFireInput = (canUseMouse && Input::IsPressMouse(kMouseLeft)) ||
		Input::IsRightTriggerDown();

	// 入力がない、または連射の間隔がまだ過ぎていなければ、撃たない
	if (!isFireInput || bubbleFireTimer_ > 0.0f) {
		return false;
	}

	bubbleFireTimer_ = PlayerConfig::kBubbleFireInterval;
	return true;
}

bool Player::TryFireNeedle(bool canUseMouse) {
	const bool isFireInput = (canUseMouse && Input::IsTriggerMouse(kMouseRight) ||
		Input::IsPadButtonTrigger(XINPUT_GAMEPAD_A));

	// 入力がない、または連射の間隔がまだ過ぎていなければ、撃たない
	if (!isFireInput || needleCooldownTimer_ > 0.0f) {
		return false;
	}

	needleCooldownTimer_ = PlayerConfig::kNeedleCooldown;
	return true;
}

bool Player::TakeDamage(int damage) {
	// 無敵の間と、もう倒れているときは、何もしない
	// - 敵に触れている間は、毎フレーム呼ばれる。ここで止めるので、被弾の音も、HPが減ったときだけ鳴る
	if (invincibleTimer_ > 0.0f || IsDead()) {
		return false;
	}

	hp_ -= damage;
	if (hp_ < 0) {
		hp_ = 0;
	}
	invincibleTimer_ = PlayerConfig::kInvincibleTime; // しばらく無敵(触れ続けて、一気にHPが減らないように)

	GameSound::PlaySE(SoundId::SePlayerTakeDamage);
	return true;
}

Vector3 Player::GetMuzzlePosition() const {
	// 大砲の根元(船の中心から、船首の方向へ kCannonOffset.z) + 大砲の向き × 砲身の長さ
	// (kCannonOffset.x は 0 なので、横のずれは考えなくてよい。高さは弾の側で kShotHeight にそろえる)
	const Vector3 cannonBase = GetPosition() + forward_ * PlayerConfig::kCannonOffset.z;
	return cannonBase + aimDirection_ * PlayerConfig::kMuzzleLength;
}

Collision::Sphere Player::GetCollider() const {
	return GameUtil::MakeCollider(GetPosition(), PlayerConfig::kRadius);
}

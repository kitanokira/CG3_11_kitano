#include "Boss.h"
#include "BossConfig.h"
#include "BossState/BossStateChase.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"
#include "../Util/GameSound.h"
#include "../Util/RangeIndicator.h"

namespace {
	// 爆発のパーティクルのグループを作って、粒の見た目を決める
	// - 横: 上から見て円形に飛び散る / 縦: 上へ跳ねて、重力で落ちる
	// - 見た目: 大きい橙 → 小さい赤になって、透明になって消える
	// - Add = 重なるほど明るく光る
	void CreateExplosionParticle() {
		using namespace BossConfig::Explosion;
		ParticleManager* particleManager = ParticleManager::GetInstance();
		particleManager->CreateParticleGroup(kParticleGroup,GetEngineResourcePath(kTexture),kMaxParticles);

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
		settings.blendMode = kBlendModeAdd;

	}
}

void Boss::Initialize(ObjModel* model, RangeIndicator* indicator) {
	object_.SetModel(model);
	indicator_ = indicator;
	object_.isVisible = false; // 出現するまでは、隠しておく

	// 通常敵との大きさの差で、ボスだと分かるようにする
	const float scale = BossConfig::kScale;
	object_.transform.scale_ = { scale, scale, scale };

	// ボスだけの Material を作って、サメらしい青灰色にする(魚のモデル自身の色は、変えない)
	Material& material = object_.CreateOwnMaterial();
	material.SetColor({ BossConfig::kBodyColor });
	baseColor_ = BossConfig::kBodyColor;   // 光り終わったときに戻す色
	hitFlashTimer_ = 0.0f;

	//1回に撃つ数だけ、先にメモリを確保しておく
	shotRequests_.reserve(BossConfig::Splash::kShotCount);

	//初回パーテイクの設定
	CreateExplosionParticle();
}

void Boss::Appear(const Vector3& position) {
	object_.transform.translation_ = { position.x, EnemyConfig::kSwimHeight, position.z };
	hp_ = BossConfig::kMaxHp;
	isActive_ = true;
	isDefeated_ = false;
	object_.isVisible = true;

	GameSound::PlaySE(SoundId::SeBossAppearance);

	// 最初の状態は「追いかける」(次の Update の最初に始まる)
	ChangeState(std::make_unique<BossStateChase>());
}

void Boss::Update(float deltaTime, const Vector3& playerPosition) {
	// 当たったときのフラッシュ
	// - 倒された直後も、光り終わって元の色に戻れるように、isActive_ を見る前に進める
	// - 0 になったフレームで1回だけ、元の色に戻す
	if (hitFlashTimer_ > 0.0f) {
		GameUtil::CountDown(hitFlashTimer_, deltaTime);
		if (hitFlashTimer_ <= 0.0f) {
			ApplyColor();
		}
	}

	if (!isActive_) {
		return;
	}

	// 予約された状態があれば、先に切り替える(前のフレームに ChangeState されたもの)
	ApplyNextState(playerPosition);

	// 今の状態に、このフレームの行動を任せる
	if (state_) {
		state_->Update(*this, deltaTime, playerPosition);
	}
}

void Boss::TakeDamage(float damage) {
	if (!isActive_) {
		return;
	}

	hp_ -= damage;

	// 体を白く光らせる(連鎖で何回も当たったときは、最後に当たったときから数え直す)
	hitFlashTimer_ = BossConfig::kHitFlashTime;
	ApplyColor();

	// 当たった音(連鎖で同じフレームに何回も当たっても、上書きで鳴らし直すだけなので、聞こえるのは1回分)
	GameSound::PlaySE(SoundId::SeBossHit);

	if (hp_ > 0.0f) {
		return; // まだ生きている
	}

	// 倒された
	hp_ = 0.0f;
	isActive_ = false;
	isDefeated_ = true;
}

void Boss::Explode() {
	object_.isVisible = false;//体を消す
	ParticleManager::GetInstance()->Emit(BossConfig::Explosion::kParticleGroup,
		GetPosition(), BossConfig::Explosion::kParticleCount);
	GameSound::PlaySE(SoundId::SeBubblePop, 1.0f, BossConfig::Explosion::kSoundPitch);

}

void Boss::StopActing() {
	// 状態を捨てる(state_ が空なら、Update は何もしないので、その場で止まる)
	if (state_) {
		state_->Exit(*this);
	}
	state_.reset();
	nextState_.reset();

	// 構えの赤を、ふだんの色に戻す。まだ撃っていない弾の頼みごとも消す
	SetColor(BossConfig::kBodyColor);
	shotRequests_.clear();

	// 鳴っている途中の、長い音を止める(構え 約1秒・突進 約2秒)
	GameSound::StopSE(SoundId::SeBossCharge);
	GameSound::StopSE(SoundId::SeBossRush);
}

void Boss::Finalize() {
	ParticleManager::GetInstance()->RemoveParticleGroup(BossConfig::Explosion::kParticleGroup);
}

/*==================================================
　　　　　状態の切り替え
===================================================*/
void Boss::ChangeState(std::unique_ptr<BossState> nextState) {
	//ここは予約するだけ
	nextState_ = std::move(nextState);
}

void Boss::ApplyNextState(const Vector3& playerPosition) {
	if (!nextState_) {
		return;//予約がない
	}

	if (state_) {
		state_->Exit(*this);
	}
	//古い状態を破棄
	state_ = std::move(nextState_);
	state_->Enter(*this, playerPosition);
}

const char* Boss::GetStateName() const {
	return state_ ? state_->GetName() : "None";
}

/*==================================================
　　　　　状態クラスから使う窓口
===================================================*/
void Boss::MoveToward(const Vector3& target, float speed, float deltaTime) {
	const Vector3 toTarget = GameUtil::Flatten(target - GetPosition());
	if (LengthSquared(toTarget) < 0.0001f) {
		return; //ほぼ同じ位置にいるときは、向きが決まらないので、動かない
	}
	FaceToward(target);
	MoveForward(speed, deltaTime);
}

void Boss::MoveForward(float speed, float deltaTime) {
	object_.transform.translation_ += forward_ * (speed * deltaTime);
}

void Boss::FaceToward(const Vector3& target) {
	const Vector3 toTarget = GameUtil::Flatten(target - GetPosition());
	if (LengthSquared(toTarget) < 0.0001f) {
		return; // 向きが決まらないので、今の向きのまま
	}
	forward_ = Normalize(toTarget);
	object_.transform.rotation_.y = GameUtil::DirectionToYaw(forward_);
}

void Boss::SetColor(const Vector4& color) {
	// 色を覚えておく(光っている間に頼まれても、光り終わったら、この色に戻る)
	baseColor_ = color;
	ApplyColor();
}

void Boss::ApplyColor() {
	const bool isFlashing = hitFlashTimer_ > 0.0f;
	object_.GetMaterial()->SetColor(isFlashing ? BossConfig::kHitFlashColor : baseColor_);
}

void Boss::RequestShot(const Vector3& position, const Vector3& direction) {
	// ここでは貯めるだけ。GamePlayScene::SpawnBossShots が読んで撃ち、ClearShotRequests で空にする
	shotRequests_.push_back({ position, direction });
}

void Boss::ShowWarningLine(const Vector3& start, const Vector3& direction, float length, float width) {

	if (indicator_ != nullptr) {
		indicator_->DrawLine(start,direction,length,width,BossConfig::kIndicatorColor);
	}
}

Collision::Sphere Boss::GetCollider() const {
	return GameUtil::MakeCollider(object_.transform.translation_, BossConfig::kRadius);
}

#include"Player.h"
#include"../Angle/Angle.h"
#include"../GameConfig.h"
#include <algorithm>
#include<cmath>
#include"../Effect/GameEffect.h" 
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif


using namespace MyMath;

void Player::Initialize(ObjModel* bodyModel, ObjModel* basketModel) {
	body_ = std::make_unique<Object3D>(bodyModel);
	basket_ = std::make_unique<Object3D>(basketModel);

	body_->transform.rotation_.y = MyMath::kPi;
	body_->isVisible = true;
	basket_->isVisible = true;
	// バスケットを体の子にする
	basket_->SetParent(body_.get());
	basket_->transform.translation_.z = kBasketOffset;
	basket_->transform.translation_.y = kBasketOffsetY;
	
}

void Player::Update() {
	const float deltaTime = TimeManager::GetDeltaTime();

	stunTimer_.Update(deltaTime);

	isDashing_ = false;   // 毎フレーム、いったん下ろす(Move の中で、条件が合えば、また立てる)
	if (!IsStunned()) {   // 硬直中は、移動できない(ダッシュもできない)
		Move();
	}

	UpdateJump(deltaTime);   // 硬直中も、重力は効かせる

	UpdateTurn();

#ifdef USE_IMGUI
	ImGui::Begin("PlayerStete");
	ImGui::DragFloat("JumpSpeed",&kJumpSpeed_,0.1f,0.1f,20.0f);
	ImGui::Separator();
	ImGui::Text("DashGauge: %.2f", dashGauge_);
	ImGui::DragFloat("DashSpeedScale", &dashSpeedScale_, 0.05f, 1.0f, 4.0f);
	ImGui::DragFloat("DashDrainPerSecond", &dashDrainPerSecond_, 0.01f, 0.0f, 3.0f);
	ImGui::DragFloat("GaugePerCatch", &gaugePerCatch_, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat("DustInterval", &kDustInterval, 0.01f, 0.01f, 0.1f);
	if (ImGui::Button("Fill Gauge")) {
		dashGauge_ = 1.0f;   // 調整用: ゲージを満タンにする
	}
	ImGui::End();
#endif


}

void Player::Move() {
	float move = 0.0f;
	if (Input::IsKeyDown(DIK_A)) move -= 1.0f; // 左
	if (Input::IsKeyDown(DIK_D)) move += 1.0f; // 右

	if (move != 0.0f) {//移動キーが押されてる時
		const int newFacing = (move > 0.0f) ? 1 : -1;//現在移動方向の向き
		if (newFacing != facing_) {                // 向きが変わった瞬間だけ旋回開始
			turnFirstRotationY_ = body_->transform.rotation_.y;
			turnTimer_ = kTimeTurn;
			facing_ = newFacing;
		}
	}

	const float deltaTime = TimeManager::GetDeltaTime();

	// ダッシュ: ENTER を押しながら移動していて、ゲージが残っているときだけ
	const bool dashKeyDown = Input::IsKeyDown(DIK_RETURN) || Input::IsKeyDown(DIK_NUMPADENTER);
	isDashing_ = (move != 0.0f) && dashKeyDown && (dashGauge_ > 0.0f);

	float speed = kPlayerSpeed_ * speedScale_;   // フィーバー中の倍率も、ここに入っている
	if (isDashing_) {
		speed *= dashSpeedScale_;                                                 // 速くなる
		dashGauge_ = std::clamp(dashGauge_ - dashDrainPerSecond_ * deltaTime, 0.0f, 1.0f);   // ゲージが減る(0 を下回らない)
	}

	//ホコリエフェクト
	if (isDashing_ && isGrounded_) {
		dustTimer_ += deltaTime;
		if (dustTimer_ >= kDustInterval) {
			dustTimer_ -= kDustInterval;
			const Vector3 footPosition = body_->transform.translation_ - Vector3{ 0.0f, kBodyHalfSize_.y, 0.0f };
			GameEffects::SpawnDust(footPosition);
		}
	}
	else {
		dustTimer_ = 0.0f;   // ダッシュをやめたら、数え直す(次に走り出した時、すぐ出る)
	}


	Vector3& pos = body_->transform.translation_;
	pos.x += move * speed * deltaTime;
	pos.x = std::clamp(pos.x, -GameConfig::kAreaHalfWidth, GameConfig::kAreaHalfWidth); // 画面の外に出さない
}

void Player::OnCatchApple() {
	// リンゴを受けるたびに、ゲージが増える(満タンを超えない)
	dashGauge_ = std::clamp(dashGauge_ + gaugePerCatch_, 0.0f, 1.0f);
}

void Player::UpdateJump(float deltaTime) {
	Vector3& pos = body_->transform.translation_;

	if (isGrounded_ && !IsStunned()&&Input::IsKeyTrigger(DIK_SPACE)) {
		velocityY_ = kJumpSpeed_;
		isGrounded_ = false;
	}

	if (!isGrounded_) {
		velocityY_ -= kGravity_ * deltaTime;    // 重力で、上向きの速さが減っていき、やがて下向きになる
		pos.y += velocityY_ * deltaTime;

		if (pos.y <= kStandY_) {                // 着地
			pos.y = kStandY_;
			velocityY_ = 0.0f;
			isGrounded_ = true;
		}
	}
}

void Player::Stomp() {
	velocityY_ = kStompJumpSpeed_;   // 上向きの速さを与える。あとは、UpdateJump が重力で戻す
	isGrounded_ = false;
}

void Player::UpdateTurn() {
	if (turnTimer_ > 0.0f) {
		turnTimer_ -= TimeManager::GetDeltaTime();
		if (turnTimer_ < 0.0f) turnTimer_ = 0.0f;
		const float t = 1.0f - turnTimer_ / kTimeTurn; // 0→1に変化する割合
		const float targetRotationY = (facing_ == 1) ? MyMath::kHalfPi : MyMath::kPi+MyMath::kHalfPi;
		body_->transform.rotation_.y = std::lerp(turnFirstRotationY_, targetRotationY, t);
	}
}

void Player::Stun(float duration) {
	stunTimer_.Start(duration);
}

//==============================================================
Vector3 Player::GetPosition() const {
	return body_->GetWorldPosition();
}

Collision::AABB Player::GetPlayerAABB() const {
	const Vector3 c = body_->GetWorldPosition();
	return { c - kBodyHalfSize_, c + kBodyHalfSize_ };
}

Collision::AABB Player::GetBasketAABB() const {
	const Vector3 c = basket_->GetWorldPosition();   // 親(体)の回転込みの、今の位置
	return { c - kBasketHalfSize_, c + kBasketHalfSize_ };
}
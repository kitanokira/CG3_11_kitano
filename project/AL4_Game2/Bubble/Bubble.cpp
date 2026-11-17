#include "Bubble.h"
#include "../Enemy/Enemy.h"
#include "../GameConfig.h"
#include "../Util/GameUtil.h"

Bubble::Bubble(ObjModel* model) : object_(model) {
	object_.isVisible = false; // 敵を閉じ込めるまでは、隠しておく

	// 泡のモデルは半径1なので、拡大率 = 半径になる
	const float radius = BubbleConfig::kRadius;
	object_.transform.scale_ = { radius, radius, radius };
}

void Bubble::Capture(Enemy* enemy) {
	capturedEnemy_ = enemy;
	capturedEnemy_->OnCaptured(); // 敵を「捕獲中」にする(移動と攻撃が止まる)
	isActive_ = true;
	object_.isVisible = true;
	Update(); // すぐに、敵の位置へ合わせる
}

void Bubble::Update() {
	if (!isActive_) {
		return;
	}
	// 敵を包むように、同じ位置に置く
	object_.transform.translation_ = capturedEnemy_->GetPosition();
}

void Bubble::Burst() {
	if (!isActive_) {
		return; // もう破裂している(2回、破裂しない)
	}

	// 敵が生きていれば、自由にする(このあと、爆発のダメージを受ける)
	if (IsEnemyAlive()) {
		capturedEnemy_->OnReleased();
	}

	capturedEnemy_ = nullptr; // 敵へのポインタを、残さない
	isActive_ = false;
	object_.isVisible = false;
}

bool Bubble::IsEnemyAlive() const {
	return capturedEnemy_ != nullptr && capturedEnemy_->IsActive();
}

Collision::Sphere Bubble::GetCollider() const {
	return GameUtil::MakeCollider(GetPosition(), BubbleConfig::kRadius);
}

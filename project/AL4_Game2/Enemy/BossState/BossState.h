#pragma once
#include"Math/Vector.h"

class Boss; //前方宣言

//ボスの状態の親クラス　Stateパターン
// 流れ: Boss::ChangeState で次の状態を予約 → 次の Boss::Update の最初に、
//       今の状態の Exit → 次の状態の Enter → 次の状態の Update の順に呼ばれる。
class BossState
{
public:
	virtual ~BossState() = default;

	//この状態に入った時に一度だけ呼ばれる。 初期化の様な物
	virtual void Enter([[maybe_unused]] Boss& boss, [[maybe_unused]] const Vector3& playerPosition) {}

	//毎フレーム呼ばれる。次の状態に移るときは、boss.ChangeState を呼ぶ

	virtual void Update(Boss& boss, float deltaTime, const Vector3& playerPosition) = 0;

	/// この状態から出るとき、1回だけ呼ばれる(後始末が要るときだけ書く)
	virtual void Exit([[maybe_unused]] Boss& boss) {
	}

	// 確認用の名前(ImGui に表示する)
	virtual const char* GetName() const = 0;
};


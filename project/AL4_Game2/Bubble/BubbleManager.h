#pragma once
#include <Engine.h>
#include<vector>
#include"Bubble.h"
#include"../Effect/Explosion.h"
#include "../Util/ObjectPool.h"

class Enemy;
class RangeIndicator;

//爆発一回分の情報まとめ
struct Blast
{
	Vector3 center;
	float radius;
	float damage;
};

// 泡と、泡の爆発をまとめて管理する。
// 泡で敵を閉じ込める(Capture)・泡を割って連鎖させる(Pop)・爆発の演出(広がる球と水しぶき)は、ここの仕事。
class BubbleManager
{
public:

	//最初に1回だけ : 泡と爆発の演出を、まとめて作っておく(水しぶきのパーティクルのグループも、ここで作る)
	void Initialize(ObjModel* bubbleModel,RangeIndicator*indicator);

	// 後片付け(水しぶきのパーティクルのグループを消す。シーンの Finalize で呼ぶ)
	void Finalize();

	// 毎フレーム: 泡を敵の位置に合わせ、爆発の演出を進める(敵の Update のあとに呼ぶ)
	void Update(float deltaTime);

	//空いてる泡で敵を閉じ込める。
	void Capture(Enemy* enemy);

	/// <summary>
	/// 泡を割って、連鎖させる(爆発の範囲にある泡も、次々に割れる)。爆発の演出も、ここで出す
	/// </summary>
	/// <param name="firstBubble">針が当たった、最初の泡</param>
	/// <returns>起きた爆発を、起きた順に並べたもの(要素の数 = 連鎖数)</returns>
	std::vector<Blast> Pop(Bubble* firstBubble);

	//中の敵が倒された泡を、消す
	void RemoveEmptyBubbles();

	ObjectPool<Bubble>& GetBubbles() {
		return bubbles_;
	}

private:
	ObjectPool<Bubble> bubbles_;       //敵を閉じ込める泡
	ObjectPool<Explosion> explosions_; //爆発演出のみため
	RangeIndicator* indicator_ = nullptr;
};


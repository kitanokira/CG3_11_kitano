#pragma once
#include <Engine.h>
#include <memory>
#include <random>
#include <vector>

/// <summary>
/// タイトル画面用の「降り続けるリンゴ」
/// ・見た目だけ(当たり判定・得点・大きくなる演出・揺れる演出は、なし)
/// ・下まで落ちたリンゴは、上に戻して、また降らせる(使い回す)
/// ・描画は、Object3D が自動で行うので、Draw は要らない
/// </summary>
class AppleRain {
public:
	/// <summary>
	/// リンゴを、最初にまとめて作る(画面全体に、ばらけさせて置く)
	/// </summary>
	void Initialize();

	/// <summary>
	/// 毎フレーム: 落とす、回す、下まで落ちたら、上へ戻す
	/// </summary>
	void Update(float deltaTime);

private:
	// リンゴ1個ぶんの情報
	struct Drop {
		std::unique_ptr<Object3D> object;   // 見た目と位置(作ると自動で描かれる)
		float fallSpeed = 0.0f;             // 落ちる速さ(1秒あたりに、下へ動く距離)
		Vector3 spinSpeed = {};             // 回る速さ(軸ごと。1秒あたりに、回る角度(ラジアン))
		float bottomY = 0.0f;               // この高さより下に落ちたら、上へ戻す(画面の下の端)
	};

	/// <summary>
	/// リンゴを、出し直す(奥行き、横の位置、大きさ、速さ、種類を、ランダムに決める)
	/// isInitial が true のときは、高さも、画面の中のランダムな場所にする(最初に、画面を埋めるため)
	/// false のときは、画面の上の端の外に置く(上から降ってくる)
	/// </summary>
	void Respawn(Drop& drop, bool isInitial);

	/// <summary>
	/// min ~ max の、ランダムな小数を返す
	/// </summary>
	float RandomRange(float min, float max);

private:
	std::vector<Drop> drops_;
	std::mt19937 random_{ std::random_device{}() };

	// リンゴの種類ごとのモデル(借りているだけ。deleteしない)
	ObjModel* normalModel_ = nullptr;
	ObjModel* rottenModel_ = nullptr;
	ObjModel* goldenModel_ = nullptr;
};

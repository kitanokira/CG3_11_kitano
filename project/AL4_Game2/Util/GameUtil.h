#pragma once
#include <cmath>
#include <numbers>
#include "Math/Vector.h"
#include "Collision/CollisionShapes.h"

// このゲームで、よく使う計算をまとめたもの。
// 上から見た平面(XZ)で遊ぶゲームなので、「高さ(y)を無視する」計算が多い。
namespace GameUtil {

	// 高さ(y)を0にしたベクトルを返す
	inline Vector3 Flatten(const Vector3& v) {
		return { v.x, 0.0f, v.z };
	}

	// 向き(XZ平面)から、Y軸まわりの回転角を求める。この角度を rotation_.y に入れると、モデルの前(+Z)が、その向きを向く
	inline float DirectionToYaw(const Vector3& direction) {
		return std::atan2(direction.x, direction.z);
	}

	//Y軸まわりの回転から向きを求める。(DirectionToYaw)の逆
	inline Vector3 YawToDirection(float yaw) {
		return {std::sin(yaw),0.0f,std::cos(yaw)};
	}

	// 角度を -π ～ +π に折り返す(例: 350度 → -10度)
	inline float WrapAngle(float angle) {
		return std::remainder(angle, 2.0f * std::numbers::pi_v<float>);
	}

	// 当たり判定用の球を作る。高さの違いで判定が外れないよう、中心の高さは0にそろえる(上から見て重なっていれば、当たり)
	inline Collision::Sphere MakeCollider(const Vector3& position, float radius) {
		return { Flatten(position), radius };
	}

	// 弾む動きの大きさ(easeOutBack という、よく使われる式)
	// - t は進み具合(0 → 1)。0 から始まり、1 を少し超えて(約 1.1 倍)、1 に戻って止まる
	// - 例: t = 0 → 0、t = 0.6 → 約 1.09、t = 1 → 1
	// - PopLogo(リザルトのロゴ)と ChainPopup(連鎖数)で使う
	inline float EaseOutBack(float t) {
		const float c1 = 1.70158f;   // 行き過ぎる量(大きくすると、大きく行き過ぎる)
		const float c3 = c1 + 1.0f;
		const float u = t - 1.0f;
		return 1.0f + c3 * u * u * u + c1 * u * u;
	}

	// タイマーを deltaTime ぶん減らす(0より小さくは、ならない)。0になったら「時間切れ」
	inline void CountDown(float& timer, float deltaTime) {
		timer -= deltaTime;
		if (timer < 0.0f) {
			timer = 0.0f;
		}
	}

} // namespace GameUtil

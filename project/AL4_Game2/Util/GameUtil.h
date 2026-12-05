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

	// タイマーを deltaTime ぶん減らす(0より小さくは、ならない)。0になったら「時間切れ」
	inline void CountDown(float& timer, float deltaTime) {
		timer -= deltaTime;
		if (timer < 0.0f) {
			timer = 0.0f;
		}
	}

} // namespace GameUtil

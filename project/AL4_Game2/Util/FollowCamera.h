#pragma once
#include"Math/Vector.h"

class Camera;

// 船の後ろから、斜めに見下ろすカメラ。船が向きを変えると、少し遅れて真後ろへ回り込む。
class FollowCamera {
public:

	//初期化　カメラを受け取る
	void Initialize(Camera* camera,const Vector3& targetPosition,float targetYaw);

	//更新処理　船の向きを少し遅れて追いかけてくる
	void Update(float deltaTime,const Vector3& targetPosition,float targetYaw);

	// 寄りと揺れを決める(終わりの演出で使う。Update より前に呼ぶ)
	// - zoomRate: 距離の倍率(1 = いつもどおり、0.5 = 半分の距離まで寄る)
	// - shakeOffset: カメラの位置に足すずれ(揺れていないときは 0)
	// - 呼ばなければ、倍率 1・ずれ 0 のまま(今までどおり)
	void SetEffect(float zoomRate, const Vector3& shakeOffset);

	// カメラが向いている角度(右スティックで狙うときに、画面の上 = カメラの前、にするのに使う)
	float GetYaw() const {return yaw_;}

private:
	// 今の yaw_ と船の位置から、カメラの位置と回転を決めて、行列を更新する
	void ApplyToCamera(const Vector3& targetPosition);

	Camera* camera_ = nullptr; //動かすカメラ
	float yaw_ = 0.0f;  //今のカメラの向き

	float zoomRate_ = 1.0f;       // 距離の倍率(1 = いつもどおり)
	Vector3 shakeOffset_ = {};    // 位置に足す揺れのずれ
};

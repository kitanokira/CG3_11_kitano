#pragma once
#include <Engine.h>
#include <memory>

/// <summary>
/// 背景の天球(カメラを、すっぽり包む、大きな球)
/// ・ライトの影響を受けない(絵の色が、そのまま出る)
/// ・カメラの位置に、毎フレーム、中心を合わせる(カメラが動いても、球の端に近づかない)
/// ・ゆっくり回る
/// ・Title / Game / Result の、どのシーンでも、同じクラスを使う
/// </summary>
class SkyDome {
public:
	/// <summary>
	/// 準備する。rotateSpeed は、1秒あたりに回る角度(ラジアン)
	/// </summary>
	void Initialize(float rotateSpeed);

	/// <summary>
	/// 毎フレーム: 回して、中心を、カメラの位置に合わせる
	/// </summary>
	void Update(float deltaTime, const Vector3& cameraPosition);

private:
	std::unique_ptr<Object3D> object_;   // 見た目と位置(作ると自動で描かれる)
	float rotateSpeed_ = 0.0f;           // 回る速さ(ラジアン/秒)
};

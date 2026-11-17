#pragma once
#include <Engine.h>

// 弾の共通部分(まっすぐ飛んで、時間がたつと消える)。
// 泡弾(BubbleProjectile)と針(NeedleProjectile)が、これを継承する(違うのは、速さ・見た目だけ)。
// ObjectPool で使い回す: 撃つときに Fire、当たったら Deactivate で「空き」に戻す。
class Projectile {
public:
	// 弾の種類ごとに違う値(継承先のコンストラクタが渡す)
	struct Settings {
		float speed;      // 速さ
		float lifeTime;   // 何秒で消えるか
		float radius;     // 当たり判定の半径
	};

	/// <param name="model">見た目のモデル(持ち主ではない。ModelManager が持つ)</param>
	Projectile(ObjModel* model, const Settings& settings);
	virtual ~Projectile() = default;

	/// <summary>
	/// 撃つ(位置と向きを決めて、表示する)
	/// </summary>
	/// <param name="position">出る位置(高さは、FieldConfig::kShotHeight にそろえる)</param>
	/// <param name="direction">飛ぶ向き(長さ1。高さは無視する)</param>
	void Fire(const Vector3& position, const Vector3& direction);

	/// <summary>
	/// 毎フレーム: まっすぐ進み、寿命が来たら消える
	/// </summary>
	void Update(float deltaTime);

	/// <summary>
	/// 消す(非表示にして、「空き」に戻す)
	/// </summary>
	void Deactivate();

	// 飛んでいる最中か(false なら、空いているので、次に撃つときに使える)
	bool IsActive() const { return isActive_; }

	// 当たり判定の球
	Collision::Sphere GetCollider() const;

protected:
	Object3D object_;   // 見た目と位置(大きさや色は、継承先のコンストラクタが決める)

private:
	Settings settings_;
	Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };   // 速度(1秒に進む量)
	float lifeTimer_ = 0.0f;                    // 消えるまでの残り秒
	bool isActive_ = false;
};

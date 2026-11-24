#pragma once
#include<Engine.h>
#include<memory>
#include<vector>

//攻撃範囲や爆発範囲を表示する
//だせる形は「円」と「帯」も２つ
// 使い方は「その場で頼む」
//　出したいものがあるクラスが、そのフレームの間に DrawCircle / DrawLine を呼ぶ
// 1フレームに出せる数には上限がある(IndicatorConfig)。上限を超えた分は、表示されない。
class RangeIndicator
{
public:
	//初期化 上限分を用意しておく
	void Initialize(ObjModel* circleModel,ObjModel* squearModel);

	//毎フレーム　最初に呼ぶリセット
	void Reset();

	//円を表示する
	void DrawCircle(const Vector3& center, float radius, const Vector4& color);

	/// 帯(向きのある長方形)を表示する
	/// </summary>
	/// <param name="start">始まりの点(高さは無視する)</param>
	/// <param name="direction">伸びる向き(長さ1。高さは無視する)</param>
	/// <param name="length">長さ(始まりの点から、どこまで伸ばすか)</param>
	/// <param name="width">幅</param>
	/// <param name="color">色(α が 1 より小さいと、半透明になる)</param>
	void DrawLine(const Vector3& start, const Vector3& direction, float length, float width, const Vector4& color);

private:
	// 同じ形の Object3D をまとめたもの(使い回す箱)
	struct ShapeList {
		std::vector<std::unique_ptr<Object3D>> objects;   // 作っておいた形(Object3D はコピーできないので、unique_ptr で持つ)
		size_t usedCount = 0;                             // このフレームに、前から何個使ったか
	};

	// 形を count 個作って、隠しておく
	static void CreateShapes(ShapeList& list, ObjModel* model, size_t count);

	// 前のフレームに使った形を隠して、使った数を0に戻す
	static void HideUsed(ShapeList& list);

	// このフレームで、まだ使っていない次の形を取り出す(上限に達していたら nullptr)
	static Object3D* TakeNext(ShapeList& list, const Vector4& color);

	ShapeList circles_;   // 円
	ShapeList lines_;     // 帯
};


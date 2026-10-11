#pragma once
#include"Vector.h"
#include"Math/Matrix/Matrix4x4.h"
#include"DirectStruct.h"

struct Transform
{
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;

	// 複合代入演算子 += （Vector3のoperator+=を利用）
	Transform& operator+=(const Transform& other) {
		scale += other.scale;
		rotate += other.rotate;
		translate += other.translate;
		return *this;
	}
};

// 非メンバの + （Vector3のoperator+を利用）
inline Transform operator+(Transform lhs, const Transform& rhs) {
	lhs += rhs;
	return lhs;
}

//1. 平行移動行列
Matrix4x4 MakeTranslateMatrix(const Vector3& translate);
//2. 拡大縮小行列
Matrix4x4 MakeScaleMatrix(const Vector3& scale);
//3.　座標変換
Vector3 VectorTransform(const Vector3& vector, const Matrix4x4& matrix);
//4.正規化
Vector3 Normalize(const Vector3& v);
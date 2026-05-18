#pragma once
#include"../Math/Vector.h"
#include"../Math/Matrix/Matrix4x4.h"

struct Transform
{
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;

};

//1. 平行移動行列
Matrix4x4 MakeTranslateMatrix(const Vector3& translate);
//2. 拡大縮小行列
Matrix4x4 MakeScaleMatrix(const Vector3& scale);
//3.　座標変換
Vector3 VectorTransform(const Vector3& vector, const Matrix4x4& matrix);
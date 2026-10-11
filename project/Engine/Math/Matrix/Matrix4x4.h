#pragma once
#include"Math/Vector.h"

struct Matrix4x4
{
	float m[4][4];
};

//1. 行列の加法
Matrix4x4 Add(const Matrix4x4& m1, const Matrix4x4& m2);
//2. 行列の減法
Matrix4x4 Subtract(const Matrix4x4& m1, const Matrix4x4& m2);
//3. 行列の積
Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2);
//4. 逆行列
Matrix4x4 Inverse(const Matrix4x4& m);
//5. 転置行列
Matrix4x4 Transpose(const Matrix4x4& m);
//6. 単位行列の作成
Matrix4x4 MakeIdentity4x4();



/*=======
　回転
========*/
//1. X軸回転行列
Matrix4x4 MakeRotateXMatrix(float radius);
//2. Y軸回転行列
Matrix4x4 MakeRotateYMatrix(float radius);
//3. Z軸回転行列
Matrix4x4 MakeRotateZMatrix(float radius);

//3次元アフェイン変換
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);

//1.透視投影行列
Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearChip, float farChip);
//2.正射影行列
Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearChip, float farChip);
//3.ビューポート変換行列
Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth);
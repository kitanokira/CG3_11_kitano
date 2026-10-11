#include"Matrix4x4.h"
#include <cmath>
#include"Math/Transform.h"

//加算
Matrix4x4 Add(const Matrix4x4& m1, const Matrix4x4& m2) {
	Matrix4x4 result{};
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			result.m[i][j] = m1.m[i][j] + m2.m[i][j];
		}
	}
	return result;
}

//減算
Matrix4x4 Subtract(const Matrix4x4& m1, const Matrix4x4& m2) {
	Matrix4x4 result{};
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			result.m[i][j] = m1.m[i][j] - m2.m[i][j];
		}
	}
	return result;
}

//除算
Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2) {
	Matrix4x4 result = {};
	for (int i = 0; i < 4; ++i) { // m1の行
		for (int j = 0; j < 4; ++j) { // m2の列
			for (int k = 0; k < 4; ++k) { // 積の和
				result.m[i][j] += m1.m[i][k] * m2.m[k][j];
			}
		}
	}
	return result;

}

//逆数
Matrix4x4 Inverse(const Matrix4x4& m) {
	// 1行目と2行目の2x2行列式
	float s0 = m.m[0][0] * m.m[1][1] - m.m[0][1] * m.m[1][0];
	float s1 = m.m[0][0] * m.m[1][2] - m.m[0][2] * m.m[1][0];
	float s2 = m.m[0][0] * m.m[1][3] - m.m[0][3] * m.m[1][0];
	float s3 = m.m[0][1] * m.m[1][2] - m.m[0][2] * m.m[1][1];
	float s4 = m.m[0][1] * m.m[1][3] - m.m[0][3] * m.m[1][1];
	float s5 = m.m[0][2] * m.m[1][3] - m.m[0][3] * m.m[1][2];

	// 2. 下2行 (行2, 行3) の組み合わせ
	float c5 = m.m[2][2] * m.m[3][3] - m.m[2][3] * m.m[3][2];
	float c4 = m.m[2][1] * m.m[3][3] - m.m[2][3] * m.m[3][1];
	float c3 = m.m[2][1] * m.m[3][2] - m.m[2][2] * m.m[3][1];
	float c2 = m.m[2][0] * m.m[3][3] - m.m[2][3] * m.m[3][0];
	float c1 = m.m[2][0] * m.m[3][2] - m.m[2][2] * m.m[3][0];
	float c0 = m.m[2][0] * m.m[3][1] - m.m[2][1] * m.m[3][0];

	// 3. 行列式 (Determinant)
	float det = s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;

	if (std::abs(det) < 1e-6f) return MakeIdentity4x4();

	float invDet = 1.0f / det;
	Matrix4x4 result;

	// 4. 余因子行列の計算 (スライドの転置の考えを考慮)
	// result.m[row][col]
	result.m[0][0] = (m.m[1][1] * c5 - m.m[1][2] * c4 + m.m[1][3] * c3) * invDet;
	result.m[1][0] = (-m.m[1][0] * c5 + m.m[1][2] * c2 - m.m[1][3] * c1) * invDet;
	result.m[2][0] = (m.m[1][0] * c4 - m.m[1][1] * c2 + m.m[1][3] * c0) * invDet;
	result.m[3][0] = (-m.m[1][0] * c3 + m.m[1][1] * c1 - m.m[1][2] * c0) * invDet;

	result.m[0][1] = (-m.m[0][1] * c5 + m.m[0][2] * c4 - m.m[0][3] * c3) * invDet;
	result.m[1][1] = (m.m[0][0] * c5 - m.m[0][2] * c2 + m.m[0][3] * c1) * invDet;
	result.m[2][1] = (-m.m[0][0] * c4 + m.m[0][1] * c2 - m.m[0][3] * c0) * invDet;
	result.m[3][1] = (m.m[0][0] * c3 - m.m[0][1] * c1 + m.m[0][2] * c0) * invDet;

	result.m[0][2] = (m.m[3][1] * s5 - m.m[3][2] * s4 + m.m[3][3] * s3) * invDet;
	result.m[1][2] = (-m.m[3][0] * s5 + m.m[3][2] * s2 - m.m[3][3] * s1) * invDet;
	result.m[2][2] = (m.m[3][0] * s4 - m.m[3][1] * s2 + m.m[3][3] * s0) * invDet;
	result.m[3][2] = (-m.m[3][0] * s3 + m.m[3][1] * s1 - m.m[3][2] * s0) * invDet;

	result.m[0][3] = (-m.m[2][1] * s5 + m.m[2][2] * s4 - m.m[2][3] * s3) * invDet;
	result.m[1][3] = (m.m[2][0] * s5 - m.m[2][2] * s2 + m.m[2][3] * s1) * invDet;
	result.m[2][3] = (-m.m[2][0] * s4 + m.m[2][1] * s2 - m.m[2][3] * s0) * invDet;
	result.m[3][3] = (m.m[2][0] * s3 - m.m[2][1] * s1 + m.m[2][2] * s0) * invDet;

	return result;
}

//転置
Matrix4x4 Transpose(const Matrix4x4& m) {
	Matrix4x4 res;

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			// 行(i) と 列(j) を入れ替えて代入する
			res.m[i][j] = m.m[j][i];
		}
	}

	return res;
}


Matrix4x4 MakeIdentity4x4() {
	Matrix4x4 res;
	// 全て0で初期化してから
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res.m[i][j] = 0.0f;
		}
	}
	// 対角線だけ1にする
	res.m[0][0] = 1.0f;
	res.m[1][1] = 1.0f;
	res.m[2][2] = 1.0f;
	res.m[3][3] = 1.0f;

	return res;
}


//回転
#pragma region 
//X軸回転
Matrix4x4 MakeRotateXMatrix(float radian) {
	Matrix4x4 res;
	// 全て0で初期化してから
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res.m[i][j] = 0.0f;
		}
	}
	float s = std::sin(radian);
	float c = std::cos(radian);

	res.m[0][0] = 1.0f;
	res.m[1][1] = c;  res.m[1][2] = s;
	res.m[2][1] = -s; res.m[2][2] = c;
	res.m[3][3] = 1.0f;

	return res;
}

//Y軸回転
Matrix4x4 MakeRotateYMatrix(float radian) {
	Matrix4x4 res;
	// 全て0で初期化してから
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res.m[i][j] = 0.0f;
		}
	}
	float s = std::sin(radian);
	float c = std::cos(radian);

	res.m[1][1] = 1.0f;
	res.m[0][0] = c;  res.m[0][2] = -s;
	res.m[2][0] = s;  res.m[2][2] = c;
	res.m[3][3] = 1.0f;

	return res;
}

//Z軸回転
Matrix4x4 MakeRotateZMatrix(float radian) {
	Matrix4x4 res;
	// 全て0で初期化してから
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res.m[i][j] = 0.0f;
		}
	}
	float s = std::sin(radian);
	float c = std::cos(radian);

	res.m[0][0] = c;  res.m[0][1] = s;
	res.m[1][0] = -s;  res.m[1][1] = c;
	res.m[2][2] = 1.0f;
	res.m[3][3] = 1.0f;

	return res;
}
#pragma endregion

//3次元アフェイン変換
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate) {
	Matrix4x4 scaleMatrix = MakeScaleMatrix(scale);

	Matrix4x4 rotateXMatrix = MakeRotateXMatrix(rotate.x);
	Matrix4x4 rotateYMatrix = MakeRotateYMatrix(rotate.y);
	Matrix4x4 rotateZMatrix = MakeRotateZMatrix(rotate.z);
	Matrix4x4 rotateXYZMatrix = Multiply(rotateXMatrix, Multiply(rotateYMatrix, rotateZMatrix));

	Matrix4x4 translateMatrix = MakeTranslateMatrix(translate);

	//結合(S -> R -> T の順)
	Matrix4x4 res = Multiply(scaleMatrix, rotateXYZMatrix);
	res = Multiply(res, translateMatrix);

	return res;
}

//透視投影行列
Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearChip, float farChip) {
	// cot(x) = 1 / tan(x) です
	float h = 1.0f / tanf(fovY / 2.0f); // 垂直方向の倍率
	float w = h / aspectRatio;

	// 2. 行列の中身を埋める
	Matrix4x4 res;

	// 1行目：X成分（アスペクト比と視野角）
	res.m[0][0] = w;    res.m[0][1] = 0.0f; res.m[0][2] = 0.0f; res.m[0][3] = 0.0f;

	// 2行目：Y成分（視野角）
	res.m[1][0] = 0.0f; res.m[1][1] = h;    res.m[1][2] = 0.0f;  res.m[1][3] = 0.0f;

	// 3行目：Z成分（ここがスライドのオレンジ枠部分）
	res.m[2][0] = 0.0f; res.m[2][1] = 0.0f; res.m[2][2] = farChip / (farChip - nearChip);   res.m[2][3] = 1.0f;

	// 4行目：Zの移動成分
	res.m[3][0] = 0.0f; res.m[3][1] = 0.0f; res.m[3][2] = (-nearChip * farChip) / (farChip - nearChip); res.m[3][3] = 0.0f;

	return res;

}

//正射影行列
Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearChip, float farChip) {
	Matrix4x4 res{};

	//1行目:X成分
	res.m[0][0] = 2.0f / (right - left);
	res.m[0][1] = 0.0f;
	res.m[0][2] = 0.0f;
	res.m[0][3] = 0.0f;

	//2行目:y成分
	res.m[1][0] = 0.0f;
	res.m[1][1] = 2.0f / (top - bottom);
	res.m[1][2] = 0.0f;
	res.m[1][3] = 0.0f;

	//3行目:Z成分
	res.m[2][0] = 0.0f;
	res.m[2][1] = 0.0f;
	res.m[2][2] = 1.0f / (farChip - nearChip);
	res.m[2][3] = 0.0f;

	//4行目:各軸の平行移動
	res.m[3][0] = (left + right) / (left - right);
	res.m[3][1] = (top + bottom) / (bottom - top);
	res.m[3][2] = nearChip / (nearChip - farChip);
	res.m[3][3] = 1.0f;

	return res;
}

//ビューポート変換行列
Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth) {
	Matrix4x4 res{};

	// 1行目：X座標を [-1, 1] から [x, x + width] へ
	res.m[0][0] = width / 2.0f;
	res.m[0][1] = 0.0f;
	res.m[0][2] = 0.0f;
	res.m[0][3] = 0.0f;

	// 2行目：Y座標を [-1, 1] から [y, y + height] へ
	res.m[1][0] = 0.0f;
	res.m[1][1] = -height / 2.0f;
	res.m[1][2] = 0.0f;
	res.m[1][3] = 0.0f;

	// 3行目：Z座標を [0, 1] から [minZ, maxZ] へ
	res.m[2][0] = 0.0f;
	res.m[2][1] = 0.0f;
	res.m[2][2] = maxDepth - minDepth;
	res.m[2][3] = 0.0f;

	// 4行目：中心位置のオフセット
	res.m[3][0] = left + (width / 2.0f);
	res.m[3][1] = top + (height / 2.0f);
	res.m[3][2] = minDepth;
	res.m[3][3] = 1.0f;

	return res;
}
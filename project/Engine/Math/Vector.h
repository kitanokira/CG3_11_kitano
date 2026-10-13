#pragma once
#include <cmath>

struct Vector2 {
    float x;
    float y;
};

struct Vector3 {
    float x;
    float y;
    float z;
};

struct Vector4 {
    float x;
    float y;
    float z;
    float w;
};


// 加算
inline Vector3 operator+(const Vector3& a, const Vector3& b) {
    return { a.x + b.x, a.y + b.y, a.z + b.z };
}

inline Vector3 operator-(const Vector3& a, const Vector3& b) {
    return { a.x - b.x, a.y - b.y, a.z - b.z };
}



inline Vector3 operator*(const Vector3& a, float s) {
    return { a.x * s, a.y * s, a.z * s };
}

inline Vector3& operator*=(Vector3& a, float s) {
    a.x *= s;
    a.y *= s;
    a.z *= s;
    return a;
}

// 複合代入
inline Vector3& operator+=(Vector3& a, const Vector3& b) {
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}
inline Vector3& operator-=(Vector3& a, const Vector3& b) {
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    return a;
}

// 符号反転(-v)
inline Vector3 operator-(const Vector3& v) {
    return { -v.x, -v.y, -v.z };
}

// 内積(2本のベクトルが、どれだけ同じ向きか。直角なら0)
inline float Dot(const Vector3& a, const Vector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 外積(2本のベクトルの両方に、直角なベクトル)
inline Vector3 Cross(const Vector3& a, const Vector3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

// 長さの2乗(平方根を使わないので速い。長さの比較には、こちらを使うとよい)
inline float LengthSquared(const Vector3& v) {
    return Dot(v, v);
}

// 長さ
inline float Length(const Vector3& v) {
    return std::sqrt(LengthSquared(v));
}
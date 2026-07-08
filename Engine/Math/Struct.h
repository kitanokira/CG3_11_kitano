#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include"Vector.h"
#include"Matrix/Matrix4x4.h"

struct VertexData {
	Vector4 position;
	Vector2 texcoord;
	Vector3 normal;
};

enum class LightingMode : int32_t
{
	None = 0,
	Lambert = 1,
	HalfLambert = 2,
};

struct  Material
{
	Vector4 color;
	int32_t lightingMode;
	float padding[3];
	Matrix4x4 uvTransform;
};

struct TransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
};

struct DirectionalLight {
	Vector4 color;      // ライトの色
	Vector3 direction;  // ライトの向き
	float intensity;    // 輝度（明るさ）
};

struct  MaterialData
{
	std::string textrueFilePath;
};

// ModelData構造体
struct ModelData {
	std::vector<VertexData> vertices;
	MaterialData material;
};


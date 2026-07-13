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

struct TransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
};

struct DirectionalLight {
	Vector4 color;      // ライトの色
	Vector3 direction;  // ライトの向き
	float intensity;    // 輝度（明るさ）
};

struct  ObjMaterialData
{
	std::string textrueFilePath;
};

// ModelData構造体
struct ModelData {
	std::vector<VertexData> vertices;
	ObjMaterialData  material;
};


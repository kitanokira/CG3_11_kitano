#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include"Vector.h"
#include"Math/Matrix/Matrix4x4.h"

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

struct ObjMaterialData {
	std::string textureFilePath;

	// MTLファイルから読む見た目の設定(MTLに書かれていなければ、Materialの既定値のまま)
	Vector4 diffuseColor = { 1.0f, 1.0f, 1.0f, 1.0f }; // Kd(rgb) と d(α)
	Vector3 specularColor = { 1.0f, 1.0f, 1.0f };      // Ks
	float shininess = 20.0f;                           // Ns
};

struct MeshData {
	std::vector<VertexData> vertices;
	ObjMaterialData material;
};

struct ModelData {
	std::vector<MeshData> meshes;
};


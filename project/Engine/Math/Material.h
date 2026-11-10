#pragma once
#include"Transform.h"
#include"Color.h"
#include <d3d12.h>
#include <wrl.h>
#include <cassert>

enum class LightingMode {
	None,
	Lambert,
	HalfLambert,
};

// GPUに転送するデータ(PS用)
struct MaterialData {
	Vector4 color;
	int32_t lightingMode;
	Vector3 specularColor;  //Specularの色・強さ(黒にすればテカリなし)
	float shininess;        //Specularの鋭さ
	float reflectivity;     //環境マッピング(空の映り込み)。正面から見たときの強さ(F0)。0=反射の計算をしない。ふちほど強くなる(フレネル)
	float padding[2];          // 16byteアライメント調整用
	Matrix4x4 uvTransform;
};

class Material {
public:
	Material() = default;
	~Material() = default;

	// コピー禁止
	Material(const Material&) = delete;
	Material& operator=(const Material&) = delete;

	// ムーブ許可（publicに！）
	Material(Material&&) noexcept = default;
	Material& operator=(Material&&) noexcept = default;

	/// <summary>
	/// 定数バッファの生成・Mapを行う(最初に1回だけ呼ぶ)
	/// </summary>
	void Initialize();

	/// <summary>
	/// 保持しているデータを定数バッファに転送する(値を変えた後、Draw前に呼ぶ)
	/// </summary>
	void TransferData();

	D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const {
		return constBuffer_->GetGPUVirtualAddress();
	}

	/// <summary>
	/// GPUに転送済みのデータ(色、UV変換など)を読む
	/// まとめ描画で、複数のMaterialを1つのバッファに並べるときに使う
	/// </summary>
	const MaterialData& GetData() const {
		assert(constMap_);
		return *constMap_;
	}

	/// <summary>
	/// ImGuiで色・UVTransform・LightingModeを編集するUIを表示する
	/// </summary>
	void DrawImGui(const char* label = "Material");

public:
	void SetColor(const Vector4& color) {
		color_ = color;
		constMap_->color = color_;
	}
	void SetColor(uint32_t colorCode) {
		SetColor(ColorCodeToVector4(colorCode));
	}

	void SetLightingMode(LightingMode mode) {
		lightingMode_ = mode;
		constMap_->lightingMode = static_cast<int32_t>(lightingMode_);
	}
	void SetUVTransform(const Matrix4x4& uvTransform) {
		uvTransform_ = uvTransform;
		constMap_->uvTransform = uvTransform_;
	}

	void SetUVTransform(const Transform& uvTransform) {
		uvTransformParameter_ = uvTransform;

		uvTransform_ = MakeAffineMatrix(
			uvTransform.scale,
			uvTransform.rotate,
			uvTransform.translate);
		constMap_->uvTransform = uvTransform_;
	}

	void SetShininess(float shininess) {
		shininess_ = shininess;
		constMap_->shininess = shininess_;
	}

	void SetSpecularColor(const Vector3& specularColor) {
		specularColor_ = specularColor;
		constMap_->specularColor = specularColor_;
	}
	const Vector3& GetSpecularColor() const {
		return specularColor_;
	}

	// 環境マッピング(空の映り込み)の、正面から見たときの強さ(F0)。0なら、反射の計算をしない
	// 見る角度が浅い(ふち)ほど、反射が強くなる(フレネル)。水やガラスは0.04前後、金属は0.5以上
	void SetReflectivity(float reflectivity) {
		reflectivity_ = reflectivity;
		constMap_->reflectivity = reflectivity_;
	}
	float GetReflectivity() const {
		return reflectivity_;
	}

	const Vector4& GetColor() const {
		return color_;
	}

	LightingMode GetLightingMode() const {
		return lightingMode_;
	}

	Transform& GetUVTransform() {
		return uvTransformParameter_;
	}

	const Transform& GetUVTransform() const {
		return uvTransformParameter_;
	}

	float GetShininess() const {
		return shininess_;
	}

private:
	Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	LightingMode lightingMode_ = LightingMode::HalfLambert;
	Matrix4x4 uvTransform_ = {}; // Initializeで単位行列にする
	Transform uvTransformParameter_ = {};
	float shininess_ = 20.0f; // デフォルトのハイライトの鋭さ
	Vector3 specularColor_ = { 1.0f, 1.0f, 1.0f };
	float reflectivity_ = 0.0f; // 初期値0 = 反射の計算をしない(今までと同じ見た目)

	Microsoft::WRL::ComPtr<ID3D12Resource> constBuffer_;
	MaterialData* constMap_ = nullptr;

	void CreateConstBuffer();
	void Map();
};
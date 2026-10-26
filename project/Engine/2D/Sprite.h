#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <memory>
#include "Math/Material.h"

// GPUに転送するデータ(Sprite.VS.hlslのTransformationMatrixと一致)
struct ConstBufferDataSpriteTransform {
	Matrix4x4 WVP;
	Matrix4x4 World;
};

class Sprite
{
public:
	/// <summary>
	/// 静的初期化(頂点・インデックスバッファを1回だけ生成する。Engine初期化時に呼ぶ)
	/// </summary>
	static void StaticInitialize();

	/// <summary>
	/// 静的終了処理(Engine終了時に呼ぶ)
	/// </summary>
	static void StaticTerminate();

	/// <summary>
	/// スプライト生成
	/// </summary>
	static std::unique_ptr<Sprite> Create(uint32_t textureHandle, Vector2 position, Vector4 color = { 1,1,1,1 },
		Vector2 anchorPoint = { 0.0f, 0.0f }, bool isFlipX = false, bool isFlipY = false);

	~Sprite();

	void SetTexture(uint32_t textureHandle) {
		textureHandle_ = textureHandle;
	}
	uint32_t GetTextureHandle() const {
		return textureHandle_;
	}

	/// <summary>
	/// 今セットされているテクスチャの、元のサイズ(ピクセル)を返す
	/// </summary>
	Vector2 GetTextureOriginalSize() const;

	// テクスチャの切り出し範囲(ピクセル単位)。左上と、切り出すサイズ
	void SetTextureLeftTop(const Vector2& textureLeftTop) {
		textureLeftTop_ = textureLeftTop; dirty_ = true;
	}
	const Vector2& GetTextureLeftTop() const {
		return textureLeftTop_;
	}

	void SetTextureSize(const Vector2& textureSize) {
		textureSize_ = textureSize; dirty_ = true;
	}
	const Vector2& GetTextureSize() const {
		return textureSize_;
	}

	void SetPosition(const Vector2& position) {
		position_ = position; dirty_ = true;
	}
	const Vector2& GetPosition() const {
		return position_;
	}

	void SetRotation(float rotation) {
		rotation_ = rotation; dirty_ = true;
	}
	float GetRotation() const {
		return rotation_;
	}

	void SetSize(const Vector2& size) {
		size_ = size; dirty_ = true;
	}
	const Vector2& GetSize() const {
		return size_;
	}

	void SetAnchorPoint(const Vector2& anchorPoint) {
		anchorPoint_ = anchorPoint; dirty_ = true;
	}
	const Vector2& GetAnchorPoint() const {
		return anchorPoint_;
	}

	void SetColor(const Vector4& color) {
		color_ = color;
		material_.SetColor(color_); // 即GPU反映
	}
	const Vector4& GetColor() const {
		return color_;
	}

	void SetIsFlipX(bool isFlipX) {
		isFlipX_ = isFlipX; dirty_ = true;
	}
	bool GetIsFlipX() const {
		return isFlipX_;
	}

	void SetIsFlipY(bool isFlipY) {
		isFlipY_ = isFlipY; dirty_ = true;
	}
	bool GetIsFlipY() const {
		return isFlipY_;
	}

	void SetUVTransform(const Transform& uvTransform) {
		uvTransform_ = uvTransform; dirty_ = true;
	}
	const Transform& GetUVTransform() const {
		return uvTransform_;
	}

	/// <summary>
	/// 描画の登録(SpriteBatcherに「描いてほしい」を出す。実際に描かれるのはEndFrame)
	/// </summary>
	void Draw();

	/// <summary>
	/// ImGuiでSpriteのパラメータを編集するUIを表示する
	/// </summary>
	void DrawImGui(const char* label = "Sprite");

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class Sprite;
	};
	explicit Sprite(ConstructorKey) {}

private:
	// SpriteBatcherが、Flushの中でDrawImmediateを呼べるようにする
	friend class SpriteBatcher;

	/// <summary>
	/// その場で描く(PSOのbindも内部で行う)。SpriteBatcher::Flushから呼ばれる
	/// </summary>
	void DrawImmediate();

	//基本の初期化Create()から呼ばれる
	void Initialize(uint32_t textureHandle, Vector2 position, Vector4 color,
		Vector2 anchorPoint, bool isFlipX, bool isFlipY);

	// dirty_がtrueの時だけワールド行列・UV変換行列を再計算してCBに書き込む
	void UpdateMatrixIfDirty();

	// 切り出し範囲を画像全体にして、size_ も画像の元のサイズに合わせる
	void AdjustTextureSize();

	// ─── 共有リソースの生成 ───
	static void CreateSharedVertexResource();
	// ─── 共有リソースの生成 ───
	static void CreateSharedIndexResource();

	void CreateTransformConstBuffer();


	// ─── 共有リソース(全インスタンス共通、static) ───
	static Microsoft::WRL::ComPtr<ID3D12Resource> sVertexResource_;
	static D3D12_VERTEX_BUFFER_VIEW sVertexBufferView_;
	static Microsoft::WRL::ComPtr<ID3D12Resource> sIndexResource_;
	static D3D12_INDEX_BUFFER_VIEW sIndexBufferView_;

	// ─── インスタンス固有 ───
	Microsoft::WRL::ComPtr<ID3D12Resource> transformConstBuffer_;
	ConstBufferDataSpriteTransform* transformConstMap_ = nullptr;

	Material material_; // 色・UV変換・ライティングモード(常にNone)を保持

	uint32_t textureHandle_ = 0; // Engine側の管理番号(int)

	Vector2 position_{};
	float rotation_ = 0.0f;
	Vector2 size_ = { 100.0f, 100.0f };
	Vector2 anchorPoint_ = { 0.0f, 0.0f };
	Vector4 color_ = { 1, 1, 1, 1 };

	// テクスチャの切り出し範囲(ピクセル単位。Initializeで画像全体に設定される)
	Vector2 textureLeftTop_ = { 0.0f, 0.0f };
	Vector2 textureSize_ = { 100.0f, 100.0f };

	bool isFlipX_ = false;
	bool isFlipY_ = false;

	Transform uvTransform_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };

	bool dirty_ = true;
};


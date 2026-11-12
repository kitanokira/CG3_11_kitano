#pragma once
#include "Camera/Camera.h" 
#include"Math/Vector.h"
#include "Base/ComPtr.h"
#include <d3d12.h>
#include <cstdint>
#include<memory>

class LineDrawer
{
public:
	static const uint32_t kMaxLineCount = 4096;
	static const uint32_t kMaxVertexCount = kMaxLineCount * 2;

	struct VertexPosColor {
		Vector3 pos;
		Vector4 color;
	};

	static LineDrawer* GetInstance();
	static void Terminate();

	void Initialize();
	void Reset();
	void AddLine(const Vector3& p1, const Vector3& p2, const Vector4& color);
	void AddLine(const Vector3& p1, const Vector3& p2, uint32_t colorCode);
	/// <summary>貯めた線を、指定のカメラから見た絵として描く(RenderSystem が、視点ごとに呼ぶ。線は、次のフレームの Reset まで残る)</summary>
	void Draw(const Camera& camera);

private:
	static std::unique_ptr<LineDrawer> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class LineDrawer;
	};
	explicit LineDrawer(ConstructorKey) {}

private:
	~LineDrawer() = default;
	LineDrawer(const LineDrawer&) = delete;
	LineDrawer& operator=(const LineDrawer&) = delete;
	friend std::default_delete<LineDrawer>; // unique_ptrがprivateデストラクタを呼べるようにする

	void CreateVertexBuffer();

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexBuffer_;
	D3D12_VERTEX_BUFFER_VIEW vbView_{};
	VertexPosColor* vertexMap_ = nullptr;
	uint32_t vertexCount_ = 0;

};


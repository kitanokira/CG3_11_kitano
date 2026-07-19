#pragma once
#include "../../Renderer/Camera/Camera.h" 
#include"../../../Math/Vector.h"
#include "../../ComPtr.h"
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
	void Draw();

	//カメラは毎フレーム渡すのではなく、一度セットしたら保持しておく
	void SetCamera(const Camera* camera) {
		camera_ = camera;
	}

private:
	static std::unique_ptr<LineDrawer> sInstance_;

	LineDrawer() = default;
	~LineDrawer() = default;
	LineDrawer(const LineDrawer&) = delete;
	LineDrawer& operator=(const LineDrawer&) = delete;
	friend std::default_delete<LineDrawer>; // unique_ptrがprivateデストラクタを呼べるようにする

	void CreateVertexBuffer();

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexBuffer_;
	D3D12_VERTEX_BUFFER_VIEW vbView_{};
	VertexPosColor* vertexMap_ = nullptr;
	uint32_t vertexCount_ = 0;

	// ★参照するカメラ(所有はしない、ただのポインタ)
	const Camera* camera_ = nullptr;

};


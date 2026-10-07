#include "ModelBatcher.h"
#include "../../Renderer/DirectXCommon.h"
#include "../../Renderer/PipelineManager/PipelineManager.h"
#include "../../Renderer/Camera/Camera.h"
#include "../../../Utility/Logger.h"
#include <algorithm>
#include <cassert>

// ─── C++とシェーダーの、データの大きさが合っているかを、ビルド時に確認する ───
// 合っていないと、シェーダーが、ずれた位置のデータを読んでしまう
static_assert(sizeof(ConstBufferDataWorldTransform) == 128, "Object3d.VS.hlslのTransformationMatrixと大きさが違う");
static_assert(sizeof(MaterialData) == 112, "Object3d.PS.hlslのMaterialと大きさが違う");
// ConstantBufferは、1つ64KBまで
static_assert(ModelBatcher::kMaxInstancePerDraw * sizeof(ConstBufferDataWorldTransform) <= 65536, "行列の配列が、ConstantBufferの上限(64KB)を超える");
static_assert(ModelBatcher::kMaxInstancePerDraw * sizeof(MaterialData) <= 65536, "Materialの配列が、ConstantBufferの上限(64KB)を超える");

namespace {
	// ConstantBufferのアドレスは、256バイト境界に揃える必要がある
	constexpr size_t kConstantBufferAlignment = 256;

	// シェーダーは、256個ぶんの配列として宣言している。
	// バッファの終わりの近くに、少ない個数を書いても、宣言上の範囲が、バッファの外にはみ出さないようにする余白
	constexpr size_t kPoolMarginBytes = 64 * 1024;

	constexpr size_t AlignUp(size_t value, size_t alignment) {
		return (value + alignment - 1) / alignment * alignment;
	}
}

std::unique_ptr<ModelBatcher> ModelBatcher::sInstance_ = nullptr;

ModelBatcher* ModelBatcher::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<ModelBatcher>(new ModelBatcher());
	}
	return sInstance_.get();
}

void ModelBatcher::Terminate() {
	sInstance_.reset(); // ここで確実にComPtr達が解放される
}

void ModelBatcher::Initialize() {
	poolBuffer_ = DirectXCommon::GetInstance()->CreateBufferResource(kPoolSizeBytes + kPoolMarginBytes);
	poolBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&poolMapped_));
	poolGpuAddress_ = poolBuffer_->GetGPUVirtualAddress();
	poolOffset_ = 0;
}

void ModelBatcher::Reset() {
	// 描画命令は、記録されたあとにGPUが実行するので、フレーム内で、同じ場所を書き換えてはいけない
	// 使用量を戻すのは、毎フレームの頭の、1回だけ(PostDrawでGPUの完了を待っているので、安全)
	poolOffset_ = 0;
	for (auto& requests : requests_) {
		requests.clear();
	}
}

void ModelBatcher::Submit(ObjModel* model, const WorldTransform& worldTransform,
	const Material* material, int textureHandle, RenderQueue queue) {
	assert(model != nullptr);

	// ここでは貯めるだけ。実際に描くのはFlush
	Request request;
	request.model = model;
	request.worldTransform = &worldTransform;
	request.material = material;
	request.textureHandle = textureHandle;
	requests_[static_cast<size_t>(queue)].push_back(request);
}

bool ModelBatcher::Allocate(size_t sizeBytes, void** outCpuAddress, D3D12_GPU_VIRTUAL_ADDRESS* outGpuAddress) {
	const size_t alignedSize = AlignUp(sizeBytes, kConstantBufferAlignment);// 256の倍数に、切り上げる
	if (poolOffset_ + alignedSize > kPoolSizeBytes) {// 足りなければ、失敗
		return false;
	}
	*outCpuAddress = poolMapped_ + poolOffset_;// CPUが、書き込む場所
	*outGpuAddress = poolGpuAddress_ + poolOffset_;// GPUに、渡す場所
	poolOffset_ += alignedSize;
	return true;
}

void ModelBatcher::Flush() {
	// 注文がなければ、何もしない
	bool hasRequest = false;
	for (const auto& requests : requests_) {
		if (!requests.empty()) {
			hasRequest = true;
		}
	}
	if (!hasRequest) {
		return;
	}

	assert(camera_ != nullptr && "ModelBatcher::SetCameraを、先に呼んでください");
	if (camera_ == nullptr) {
		Logger::Log("ModelBatcher: カメラが未設定のため、描画をスキップしました\n");
		for (auto& requests : requests_) {
			requests.clear();
		}
		return;
	}

	// 使う側が設定していたブレンドモードを覚えておき、最後に戻す
	const BlendMode previousBlend = PipelineManager::GetBlendMode(PipelineKind::Object3D);

	for (size_t queue = 0; queue < kQueueCount; ++queue) {
		auto& requests = requests_[queue];
		if (requests.empty()) {
			continue;
		}

		// キューに合わせてブレンドモードを切り替える(半透明だけ、通常のαブレンド)
		const bool isTransparent = (queue == static_cast<size_t>(RenderQueue::Transparent));
		SetBlendMode3D(isTransparent ? kBlendModeNormal : kBlendModeNone);

		FlushQueue(requests);
		requests.clear();
	}

	SetBlendMode3D(previousBlend);
}

void ModelBatcher::FlushQueue(std::vector<Request>& requests) {
	// (モデル、テクスチャ)が同じ注文が、隣り合うように並べ替える
	// stable_sortなので、同じ組の中では、Submitした順が保たれる
	std::stable_sort(requests.begin(), requests.end(), // 並べ替え
		[](const Request& a, const Request& b) {
			if (a.model != b.model) {
				//2つの注文の、モデルが違うなら、モデルのアドレスの、小さいほうを、前にする。
				return a.model < b.model;
			}
			//モデルが同じなら、textureHandle の、小さいほうを、前にする。
			return a.textureHandle < b.textureHandle;
		});

	// 同じ組ごとに、描く
	size_t groupBegin = 0;//今、見ている、グループの、先頭の位置
	while (groupBegin < requests.size()) {
		size_t groupEnd = groupBegin + 1;//グループの、1つ後ろの位置(グループに含まれない、最初の位置)

		while (groupEnd < requests.size() &&//リストの最後を、超えていない
			requests[groupEnd].model == requests[groupBegin].model &&//モデルが先頭と、同じ
			requests[groupEnd].textureHandle == requests[groupBegin].textureHandle) {//テクスチャが、先頭と、同じ
			++groupEnd;
		}

		//&requests[groupBegin] は「グループの先頭のアドレス」で、groupEnd - groupBegin が「個数」
		DrawGroup(&requests[groupBegin], groupEnd - groupBegin);
		groupBegin = groupEnd;
	}
}

void ModelBatcher::DrawGroup(const Request* group, size_t count) {
	ObjModel* model = group[0].model;
	const int textureHandle = group[0].textureHandle;
	const uint32_t meshCount = model->GetMeshCount();

	// 256個ずつに区切って描く
	for (size_t offset = 0; offset < count; offset += kMaxInstancePerDraw) {
		//「今回の区切りで、何個描くか」を、決める
		const size_t chunkCount = (std::min)(static_cast<size_t>(kMaxInstancePerDraw), count - offset);

		// この区切りで使う量(行列1つぶん + 各メッシュのMaterial)が、空いているかを先に確認する
		const size_t transformBytes = AlignUp(chunkCount * sizeof(ConstBufferDataWorldTransform), kConstantBufferAlignment);
		const size_t materialBytes = AlignUp(chunkCount * sizeof(MaterialData), kConstantBufferAlignment);
		const size_t requiredBytes = transformBytes + materialBytes * meshCount;
		if (poolOffset_ + requiredBytes > kPoolSizeBytes) {
			assert(false && "ModelBatcher: 書き込み用バッファが足りない。kPoolSizeBytesを増やしてください");
			Logger::Log("ModelBatcher: 書き込み用バッファが足りないため、描画をスキップしました\n");
			return;
		}

		// 行列を並べて書く(全メッシュで共有する)
		void* transformCpu = nullptr;
		D3D12_GPU_VIRTUAL_ADDRESS transformGpu = 0;
		Allocate(chunkCount * sizeof(ConstBufferDataWorldTransform), &transformCpu, &transformGpu);
		auto* transforms = static_cast<ConstBufferDataWorldTransform*>(transformCpu);
		for (size_t i = 0; i < chunkCount; ++i) {
			transforms[i] = group[offset + i].worldTransform->GetData();//行列を、バッファにコピーする
		}

		// メッシュごとに、Materialを並べて書いて、描く
		for (uint32_t meshIndex = 0; meshIndex < meshCount; ++meshIndex) {
			void* materialCpu = nullptr;
			D3D12_GPU_VIRTUAL_ADDRESS materialGpu = 0;
			Allocate(chunkCount * sizeof(MaterialData), &materialCpu, &materialGpu);
			auto* materials = static_cast<MaterialData*>(materialCpu);

			for (size_t i = 0; i < chunkCount; ++i) {
				// 注文でMaterialが指定されていれば、それを使う。なければメッシュ自身のMaterialを使う
				const Material* material = group[offset + i].material;
				if (material == nullptr) {
					material = &model->GetMesh(meshIndex).material;
				}
				materials[i] = material->GetData();//	Materialを、バッファにコピーする
			}

			model->DrawMeshInstanced(meshIndex, transformGpu, materialGpu,
				*camera_, textureHandle, static_cast<uint32_t>(chunkCount));
		}
	}
}

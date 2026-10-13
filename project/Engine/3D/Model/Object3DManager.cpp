#include "Object3DManager.h"
#include "Object3D.h"
#include "ObjModel.h"
#include <algorithm>
#include <cassert>

std::unique_ptr<Object3DManager> Object3DManager::sInstance_ = nullptr;

Object3DManager* Object3DManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<Object3DManager>(new Object3DManager());
	}
	return sInstance_.get();
}

void Object3DManager::Terminate() {
	sInstance_.reset();
}

void Object3DManager::Register(Object3D* object) {
	assert(object != nullptr);
	auto& objects = GetInstance()->objects_;
	assert(std::find(objects.begin(), objects.end(), object) == objects.end() && "同じObject3Dが、2回登録された");
	objects.push_back(object);
}

void Object3DManager::Unregister(Object3D* object) {
	// Terminate済みなら、一覧ごと無くなっているので、何もしない(GetInstanceを呼ぶと、作り直してしまう)
	if (sInstance_ == nullptr) {
		return;
	}
	auto& objects = sInstance_->objects_;
	// eraseなので、残りの順番は変わらない(描く順番が、フレームごとに入れ替わらないように)
	objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
}

RenderQueue Object3DManager::DecideQueue(const Object3D& object) {
	// Materialが登録されていれば、そのαで決める
	if (const Material* material = object.GetMaterial()) {
		return (material->GetColor().w < 1.0f) ? RenderQueue::Transparent : RenderQueue::Opaque;
	}

	// なければ、モデル自身のMaterial(メッシュごと)のどれかが半透明なら、半透明にする
	ObjModel* model = object.GetModel();
	for (uint32_t meshIndex = 0; meshIndex < model->GetMeshCount(); ++meshIndex) {
		if (model->GetMesh(meshIndex).material.GetColor().w < 1.0f) {
			return RenderQueue::Transparent;
		}
	}
	return RenderQueue::Opaque;
}

namespace {
// 自分の行列を計算してから、子へ進む(親の行列が先に確定するので、子は常に最新の親を使える)
void UpdateTransformRecursive(Object3D* object) {
	object->transform.TransferMatrix();
	for (Object3D* child : object->GetChildren()) {
		UpdateTransformRecursive(child);
	}
}
} // namespace

void Object3DManager::UpdateTransforms() {
	// 親(根)から順にたどるので、作った順番に関係なく、親 → 子の順になる
	// モデルを持たない親(UnityのEmpty GameObject)や、非表示の親も、子のために更新する
	for (Object3D* object : objects_) {
		if (object->GetParent() == nullptr) {
			UpdateTransformRecursive(object);
		}
	}
}

void Object3DManager::SubmitAll() {
	// 先に全員の行列を更新する(プレイヤーは、TransferMatrixを呼ばなくてよい)
	// ゲームのUpdateの途中で呼んでいても、描く直前に、もう一度最新の状態にそろえる
	UpdateTransforms();

	for (Object3D* object : objects_) {
		// 見た目(モデル)がなければ、描くものがない
		if (!object->isVisible || object->GetModel() == nullptr) {
			continue;
		}

		// 「描いてほしい」を登録するだけ。実際に描くのは、このあとのModelBatcher::Flush
		ModelBatcher::GetInstance()->Submit(
			object->GetModel(), object->transform, object->GetMaterial(), -1, DecideQueue(*object));
	}
}

#include "Object3D.h"
#include "Object3DManager.h"
#include "ModelManager.h"
#include <algorithm>
#include <cassert>

Object3D::Object3D(ObjModel* model) : model_(model) {
	transform.Initialize();
	Object3DManager::Register(this); // 作ると、自動で一覧に登録される
}

Object3D::~Object3D() {
	// 子は、親なしに戻す(ダングリングポインタを残さない)
	for (Object3D* child : children_) {
		child->parent_ = nullptr;
		child->transform.parent_ = nullptr;
	}
	// 自分が子なら、親の一覧から外れる
	SetParent(nullptr);

	Object3DManager::Unregister(this); // 壊れると、自動で一覧から外れる
}

void Object3D::SetParent(Object3D* parent) {
	if (parent_ == parent) {
		return;
	}

	// 輪になる設定(自分自身、または子孫を親にする)は、行列の計算が終わらなくなるので受け付けない
	for (const Object3D* ancestor = parent; ancestor != nullptr; ancestor = ancestor->parent_) {
		assert(ancestor != this && "親子関係が輪になる");
		if (ancestor == this) {
			return;
		}
	}

	// 前の親の一覧から外れる
	if (parent_ != nullptr) {
		auto& siblings = parent_->children_;
		siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
	}

	// 新しい親の一覧に加わる。transform側にも同じ親を教える(TransferMatrixが行列を連結する)
	parent_ = parent;
	if (parent_ != nullptr) {
		parent_->children_.push_back(this);
		transform.parent_ = &parent_->transform;
	} else {
		transform.parent_ = nullptr;
	}
}

void Object3D::UpdateTransform() {
	// 自分の行列は親の行列に依存するので、先に先祖を更新する(根 → 自分の順になる)
	if (parent_ != nullptr) {
		parent_->UpdateTransform();
	}
	transform.TransferMatrix();
}

void Object3D::SetModel(ObjModel* model) {
	model_ = model; // nullptrなら、見た目なし(描かれない)
}

void Object3D::SetModel(const std::string& filePath) {
	model_ = ModelManager::FindModel(filePath);
	// 未登録のパス(LoadModelの呼び忘れ、パスの打ち間違い)。Debugでは知らせる。Releaseでは、描かれないだけ
	assert(model_ != nullptr && "未登録のモデル。先にModelManager::LoadModelを呼ぶこと");
}

Material& Object3D::CreateOwnMaterial() {
	ownMaterial_ = std::make_unique<Material>();
	ownMaterial_->Initialize(); // 定数バッファを作る(色などは既定値)
	material_ = ownMaterial_.get();
	return *ownMaterial_;
}

void Object3D::SetMaterial(Material* material) {
	ownMaterial_.reset(); // 固有Materialがあれば捨てる(material_が指す先も無くなるので、すぐ上書きする)
	material_ = material;
}

void Object3D::ClearMaterial() {
	ownMaterial_.reset();
	material_ = nullptr;
}

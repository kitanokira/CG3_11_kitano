#include "Object3D.h"
#include "Object3DManager.h"
#include <cassert>

Object3D::Object3D(ObjModel* model) : model_(model) {
	assert(model_ != nullptr);
	transform.Initialize();
	Object3DManager::Register(this); // 作ると、自動で一覧に登録される
}

Object3D::~Object3D() {
	Object3DManager::Unregister(this); // 壊れると、自動で一覧から外れる
}

void Object3D::SetModel(ObjModel* model) {
	assert(model != nullptr);
	model_ = model;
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

#include "Object3D.h"
#include "Object3DManager.h"
#include "ModelManager.h"
#include <cassert>

Object3D::Object3D(ObjModel* model) : model_(model) {
	transform.Initialize();
	Object3DManager::Register(this); // 作ると、自動で一覧に登録される
}

Object3D::~Object3D() {
	Object3DManager::Unregister(this); // 壊れると、自動で一覧から外れる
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

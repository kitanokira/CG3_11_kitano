#include "ModelManager.h"
#include <filesystem>

std::unique_ptr<ModelManager> ModelManager::sInstance_ = nullptr;

ModelManager* ModelManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<ModelManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void ModelManager::Terminate() {
	// models_ごと壊れる → 各モデルの頂点バッファ(ComPtr)が解放される
	sInstance_.reset();
}

std::string ModelManager::MakeKey(const std::string& filePath) {
	return std::filesystem::path(filePath).lexically_normal().generic_string();
}

ObjModel* ModelManager::LoadModel(const std::string& filePath) {
	auto& models = GetInstance()->models_;
	const std::string key = MakeKey(filePath);

	// 読み込み済みなら、早期return(同じファイルを2回読まない)
	if (auto it = models.find(key); it != models.end()) {
		return it->second.get();
	}

	// "dir/file.obj" を、既存のLoadObjFileが受け取る形(ディレクトリ + ファイル名)に分ける
	const std::filesystem::path path(key);

	// 鍵を作れるのはModelManagerだけなので、ObjModelを作れるのもここだけ
	// (ObjModel:: を付ける。付けないと、ModelManager自身の鍵になってしまう)
	// コンストラクタの中で、ファイルの読み込みとGPUへの転送まで終わる
	std::unique_ptr<ObjModel> model = std::make_unique<ObjModel>(
		ObjModel::ConstructorKey(),
		path.parent_path().generic_string(),
		path.filename().generic_string());

	ObjModel* result = model.get();
	models.emplace(key, std::move(model));
	return result;
}

ObjModel* ModelManager::FindModel(const std::string& filePath) {
	// Terminate済みなら、何もない(GetInstanceを呼ぶと、作り直してしまう)
	if (sInstance_ == nullptr) {
		return nullptr;
	}
	auto& models = sInstance_->models_;
	auto it = models.find(MakeKey(filePath));
	if (it == models.end()) {
		return nullptr; // 未登録
	}
	return it->second.get();
}

#pragma once
#include <Engine.h>
#include "AssetID.h"
#include <unordered_map>

/// <summary>
/// 画像とモデルを、起動時にまとめて読み込み、IDで取り出せるようにする
/// (音は GameAudio が担当する)
/// </summary>
class GameResources {
public:
	/// <summary>
	/// 全部を読み込む。Engine::Initialize のあと、最初のシーンを作る前に、1回だけ呼ぶ
	/// </summary>
	static void LoadAll();

	/// <summary>
	/// 画像のハンドルを返す(Sprite::Create に渡す)
	/// </summary>
	static int GetTexture(TextureID id);

	/// <summary>
	/// モデルを返す(借りるだけ。deleteしない)
	/// </summary>
	static ObjModel* GetModel(ModelID id);

private:
	static inline std::unordered_map<TextureID, int> textures_;
	static inline std::unordered_map<ModelID, ObjModel*> models_;
};

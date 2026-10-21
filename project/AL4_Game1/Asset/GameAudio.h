#pragma once
#include <Engine.h>
#include "AssetID.h"
#include <unordered_map>

/// <summary>
/// 音(BGMとSE)を、起動時にまとめて読み込み、IDで鳴らせるようにする
/// 注意: エンジンの SoundManager(Engine/Audio)とは別物。名前がぶつからないように GameAudio にしている
/// </summary>
class GameAudio {
public:
	/// <summary>
	/// 全部を読み込む。Engine::Initialize のあと、最初のシーンを作る前に、1回だけ呼ぶ
	/// </summary>
	static void LoadAll();

	/// <summary>
	/// SEを1回鳴らす(読み込んでいないIDは、何もせず無視する)
	/// </summary>
	static void PlaySE(SoundID id, float volume = 1.0f);

	/// <summary>
	/// BGMをループで鳴らす。同じ曲が鳴っていれば何もしない。別の曲が鳴っていれば止めてから鳴らす
	/// </summary>
	static void PlayBGM(SoundID id, float volume = 1.0f);

	/// <summary>
	/// 鳴っているBGMを止める
	/// </summary>
	static void StopBGM();

private:
	static inline std::unordered_map<SoundID, int> sounds_;

	static inline SoundID currentBGM_ = SoundID::BGM_Title; // isBGMPlaying_ が true のときだけ意味を持つ
	static inline bool isBGMPlaying_ = false;
};

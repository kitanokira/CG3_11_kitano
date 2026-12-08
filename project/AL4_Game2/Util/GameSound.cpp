#include "GameSound.h"
#include "Audio/SoundManager.h"

namespace {
	// 今鳴っている BGM
	// - Count = 何も鳴っていない印
	// - 「鳴っているか」と「どの曲か」を、この1つの変数で表す(2つに分けると、食い違うことがある)
	SoundId sCurrentBgm = SoundId::Count;
}

void GameSound::PlayBGM(SoundId id, float volume) {
	// 同じ曲が鳴っていたら、何もしない(最初から鳴り直さない)
	if (sCurrentBgm == id) {
		return;
	}
	// 別の曲が鳴っていたら、止める
	StopBGM();

	SoundManager::Play(GameAssets::GetSound(id), true, volume);   // true = ループ
	sCurrentBgm = id;
}

void GameSound::StopBGM() {
	if (sCurrentBgm == SoundId::Count) {
		return;
	}
	// エンジンは、読み込んだときのハンドルで止める
	SoundManager::Stop(GameAssets::GetSound(sCurrentBgm));
	sCurrentBgm = SoundId::Count;
}

void GameSound::PlaySE(SoundId id, float volume) {
	SoundManager::Play(GameAssets::GetSound(id), false, volume);   // false = 1回だけ
}

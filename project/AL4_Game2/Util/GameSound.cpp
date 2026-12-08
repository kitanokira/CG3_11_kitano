#include "GameSound.h"
#include "Audio/SoundManager.h"
#include <array>

namespace {
	// 今鳴っている BGM
	// - Count = 何も鳴っていない印
	// - 「鳴っているか」と「どの曲か」を、この1つの変数で表す(2つに分けると、食い違うことがある)
	SoundId sCurrentBgm = SoundId::Count;

	// 呼び名ごとの、次に使うコピーの番号(何個か読み込んだ音を、順番に使うため)
	std::array<uint32_t, static_cast<size_t>(SoundId::Count)> sNextCopy = {};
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

void GameSound::PlaySE(SoundId id, float volume, float pitch) {
	// 使うコピーを選んで、次の番号へ進める
	// - 例: 8 個読み込んだ音なら 0, 1, …, 7, 0, 1, … の順に使う(1 個なら、いつも 0)
	uint32_t& next = sNextCopy[static_cast<size_t>(id)];
	const uint32_t copy = next % GameAssets::GetSoundCopyCount(id);
	next = copy + 1;

	// - false = 1回だけ
	// - 最後の true = 上書き(同じ音がまだ鳴っていたら、止めて最初から鳴らし直す。連射しても毎回聞こえる)
	SoundManager::Play(GameAssets::GetSound(id, copy), false, volume, pitch, true);
}

void GameSound::StopSE(SoundId id) {
	const uint32_t copyCount = GameAssets::GetSoundCopyCount(id);
	for (uint32_t copy = 0; copy < copyCount; ++copy) {
		SoundManager::Stop(GameAssets::GetSound(id, copy));
	}
}

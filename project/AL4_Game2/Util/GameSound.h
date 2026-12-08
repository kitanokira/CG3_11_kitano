#pragma once
#include "GameAssets.h"

// ゲームの音を鳴らす窓口
// - 音の読み込みは GameAssets が行う。ここは、呼び名で鳴らすだけ
// - BGM は1曲だけ鳴らす。別の曲を頼まれたら、前の曲を止めてから鳴らす
// - 同じ曲を頼まれたら何もしない(シーンの Initialize で毎回呼んでよい)
namespace GameSound {

	// BGM をループで鳴らす
	// - volume: 0.0f = 無音、1.0f = 元の音量
	void PlayBGM(SoundId id, float volume = 0.5f);

	// 鳴っている BGM を止める(何も鳴っていなければ何もしない)
	void StopBGM();

	// 効果音を1回鳴らす
	// - エンジンは、同じ音がまだ鳴っている間の Play を無視する(連打しても重ならない)
	void PlaySE(SoundId id, float volume = 1.0f);

} // namespace GameSound

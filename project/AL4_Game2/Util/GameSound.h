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
	// - 上書き: 同じ音がまだ鳴っていたら、止めて最初から鳴らし直す(連射しても毎回聞こえる。前の音は途中で切れる)
	// - 登録表で何個か読み込んだ音(GameAssets の copies)は、順番に使うので、その数まで重ねて鳴らせる(泡の破裂の連鎖など)
	// - pitch: 音の高さ(再生速度の倍率)。1.0f = そのまま、2.0f = 1オクターブ高く、速く鳴る(エンジンの上限も 2.0f)
	void PlaySE(SoundId id, float volume = 1.0f, float pitch = 1.0f);

	// 鳴っている効果音を止める(何個か読み込んだ音は、全部止める。鳴っていなければ何もしない)
	void StopSE(SoundId id);

} // namespace GameSound

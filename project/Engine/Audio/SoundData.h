#pragma once
#include<cstdint>
//#include<Windows.h>
#include <mmreg.h>
#include <vector>

// 読み込み済みの音声データ1つ分(再生に必要な3点セット)
// 授業スライドの SoundData(wfex / pBuffer / bufferSize)に当たる。
// 違い: pBuffer(new[] / delete[] で自分で管理)の代わりに、std::vector<BYTE> を使っている。
//       vectorは自動でメモリを解放するので、解放のし忘れが起きない
struct SoundData {
    // ① 波形フォーマット(チャンネル数・サンプリング周波数・ビット数など)
    //    SourceVoiceを作るときに「このフォーマットの音を鳴らす」と伝えるために使う
    WAVEFORMATEX wfex;
    // ② 波形データそのもの(PCM。メモリはvectorが自動で管理する)
    std::vector<BYTE> buffer;
    // ③ 波形データのバイト数(buffer.size()と同じ値。XAUDIO2_BUFFER::AudioBytesに渡す)
    unsigned int bufferSize;
};
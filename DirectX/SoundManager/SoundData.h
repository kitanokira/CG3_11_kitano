#pragma once
#include<cstdint>
//#include<Windows.h>
#include <mmreg.h>

//音声データ
struct SoundData {
    //波形フォーマット
    WAVEFORMATEX wfex;
    //バッファの先頭アドレス
    BYTE* pBuffer;
    //バッファのサイズ
    unsigned int bufferSize;
};
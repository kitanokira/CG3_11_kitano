#pragma once
#include<cstdint>
//#include<Windows.h>
#include <mmreg.h>
#include <vector>

//音声データ
struct SoundData {
    //波形フォーマット
    WAVEFORMATEX wfex;
    //波形データ(メモリはvectorが自動で管理する)
    std::vector<BYTE> buffer;
    //バッファのサイズ
    unsigned int bufferSize;
};
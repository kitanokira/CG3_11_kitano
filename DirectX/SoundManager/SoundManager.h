#pragma once
#include<xaudio2.h>
#include<fstream>
#include <wrl.h>
#include"../../ComPtr.h"
#include"SoundData.h"

#pragma comment(lib,"xaudio2.lib")

class SoundManager {
public:

	void Initialize();
	void Finalize();

	// 音声データの読み込み
	SoundData LoadWave(const char* filename);
	//音声データの開放
	void Unload(SoundData* soundData);
private:

private:
	ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masterVoice_ = nullptr;
};
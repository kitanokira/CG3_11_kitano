#pragma once
#include<xaudio2.h>
#include<fstream>
#include <wrl.h>
#include<vector>
#include"../../ComPtr.h"
#include"SoundData.h"

#pragma comment(lib,"xaudio2.lib")

class SoundManager {
public:
	SoundManager() = default;
	~SoundManager();

	void Initialize();
	

	/// <summary>
	/// 音声データの読み込み
	/// </summary>
	/// <param name="filePath"></param>
	/// <returns></returns>ハンドル(int)を返す
	uint32_t LoadWave(const std::string& filePath);

	/// <summary>
	/// 音声再生
	/// </summary>
	/// <param name="soundHandle"></param>
	void PlayWave(uint32_t soundHandle);

private:
	ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masterVoice_ = nullptr;

	// 読み込んだ音声データをまとめて保持(indexがそのままハンドルになる)
	std::vector<SoundData> soundDataContainer_;

	// 内部の実読み込み処理(構造体パースのみ担当)
	SoundData LoadWaveFile(const std::string& filePath);

	/// <summary>
	/// サウンドデータの解放
	/// </summary>
	/// <param name="soundData">サウンドデータ</param>
	void Unload(SoundData* soundData);

};
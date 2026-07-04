#pragma once
#include<xaudio2.h>

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

#include<fstream>
#include <wrl.h>
#include<vector>
#include"../ComPtr.h"
#include"SoundData.h"

#pragma comment(lib,"xaudio2.lib")

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

class SoundManager {
public:
	SoundManager() = default;
	~SoundManager();

	void Initialize();


	/// <summary>
	/// 音声データの読み込み(拡張子で.wav / .mp3を自動判定)
	/// </summary>
	/// <param name="filePath"></param>
	/// <returns></returns>ハンドル(int)を返す
	uint32_t LoadWave(const std::string& filePath);

	/// <summary>
	/// ハンドルを指定して再生する
	/// </summary>
	/// <param name="soundHandle">再生する音声のハンドル</param>
	/// <param name="loopFlag">ループ再生フラグ(true:ループする, false:1回だけ再生)</param>
	/// <param name="volume">音量(0.0f:無音 ～ 1.0f:元の音量。1.0fより大きい値も指定可能)</param>
	void PlayWave(uint32_t soundHandle, bool loopFlag = false,float volume = 1.0f, float pitch=1.0f);

	/// <summary>
	/// ハンドルを指定して再生を停止する
	/// </summary>
	/// <param name="soundHandle">停止する音声のハンドル</param>
	void StopWave(uint32_t soundHandle);


	/// <summary>
	/// ハンドルを指定して一時停止する(バッファは保持され、ResumeWaveで続きから再生できる)
	/// </summary>
	/// <param name="soundHandle">一時停止する音声のハンドル</param>
	void PauseWave(uint32_t soundHandle);

	/// <summary>
	/// ハンドルを指定して一時停止中の再生を再開する
	/// </summary>
	/// <param name="soundHandle">再開する音声のハンドル</param>
	void ResumeWave(uint32_t soundHandle);

private:
	ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masterVoice_ = nullptr;

	// 読み込んだ音声データをまとめて保持(indexがそのままハンドルになる)
	std::vector<SoundData> soundDataContainer_;

	// ハンドルごとに、現在再生に使っているSourceVoiceを保持
	std::vector<IXAudio2SourceVoice*> activeVoices_;

	// 内部の実読み込み処理(構造体パースのみ担当)
	SoundData LoadWaveFile(const std::string& filePath);
	SoundData LoadMp3File(const std::string& filePath);

	/// <summary>
	/// サウンドデータの解放
	/// </summary>
	/// <param name="soundData">サウンドデータ</param>
	void Unload(SoundData* soundData);

};
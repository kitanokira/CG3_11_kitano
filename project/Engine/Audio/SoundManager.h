#pragma once
#include<xaudio2.h>

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

#include<fstream>
#include <wrl.h>
#include<memory>
#include<string>
#include<vector>
#include"Base/ComPtr.h"
#include"SoundData.h"

#pragma comment(lib,"xaudio2.lib")

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

/// <summary>
/// サウンド再生を担当するクラス(XAudio2を使う)
/// </summary>
/// <remarks>
///   1. Initialize()  … XAudio2を起動する(Engine::Initializeが1回だけ呼ぶ)
///   2. LoadWave()    … ゲーム開始前に、音声ファイルを読み込んでハンドルをもらう
///                      (読み込みは重い処理なので、ゲーム中には呼ばない)
///   3. PlayWave()    … ハンドルを指定して鳴らす(何回でも鳴らせる)
///   4. デストラクタ  … 再生を止めて、XAudio2を解放してから、音声データを解放する
/// /// </remarks>
class SoundManager {
public:
	static SoundManager* GetInstance();
	// 終了処理(インスタンスを破棄する。Engine::Finalizeから呼ぶ)
	static void Terminate();

	// ---- ゲームから使う短い窓口(中身は、GetInstance()の同じ働きの関数を呼ぶだけ) ----
	// 使い方: ゲーム開始前にLoadで読み込んでハンドルを受け取り、鳴らしたいときにそのハンドルをPlayに渡す
	//   uint32_t se = SoundManager::Load(GetEngineResourcePath("sanpo.wav"));   // .wav / .mp3 が読める
	//   SoundManager::Play(se, false, 0.3f);
	static uint32_t Load(const std::string& filePath) { return GetInstance()->LoadWave(filePath); }
	static void Play(uint32_t soundHandle, bool loopFlag = false, float volume = 1.0f, float pitch = 1.0f, bool restart = false) {
		GetInstance()->PlayWave(soundHandle, loopFlag, volume, pitch, restart);
	}
	static void Stop(uint32_t soundHandle) { GetInstance()->StopWave(soundHandle); }
	static void Pause(uint32_t soundHandle) { GetInstance()->PauseWave(soundHandle); }
	static void Resume(uint32_t soundHandle) { GetInstance()->ResumeWave(soundHandle); }

	/// <summary>
	/// XAudio2エンジンとマスターボイスを作る。Media Foundationも起動する(Engine::Initializeから1回だけ呼ぶ)
	/// </summary>
	void Initialize();


	/// <summary>
	/// 音声ファイルを読み込んで、ハンドルを返す(.wav / .mp3 のどちらも読める)
	/// </summary>
	/// <remarks>
	/// 拡張子では判定せず、Media Foundationに任せて、どの形式でもPCMデータに変換して読み込む。
	/// (スライドは、wavのチャンクを自分で読む方式。こちらは、OSのデコーダに任せる方式)
	uint32_t LoadWave(const std::string& filePath);

	/// <summary>
	/// ハンドルを指定して再生する
	/// </summary>
	/// <remarks>
	/// </remarks>
	/// <param name="soundHandle">再生する音声のハンドル</param>
	/// <param name="loopFlag">ループ再生フラグ(true:ループする, false:1回だけ再生)</param>
	/// <param name="volume">音量(0.0f:無音 ～ 1.0f:元の音量。1.0fより大きい値も指定可能)</param>
	/// <param name="pitch">再生速度の倍率(1.0f:そのまま。2.0fなら、2倍速で、音も1オクターブ高くなる)</param>
	/// <param name="restart">同じ音がまだ鳴っているときの動き(false:何もしない(多重再生の防止)、true:止めて、最初から鳴らし直す(上書き))</param>
	void PlayWave(uint32_t soundHandle, bool loopFlag = false,float volume = 1.0f, float pitch=1.0f, bool restart = false);

	/// <summary>
	/// ハンドルを指定して再生を停止する(再生待ちのデータも捨てる。次のPlayWaveは、最初から鳴る)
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

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class SoundManager;
	};
	explicit SoundManager(ConstructorKey) {}

private:
	~SoundManager();
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;
	friend std::default_delete<SoundManager>;
	static std::unique_ptr<SoundManager> sInstance_;

	// XAudio2エンジン本体(COMオブジェクトなので、ComPtrで管理する)
	ComPtr<IXAudio2> xAudio2_;
	// マスターボイス = 全ての音の最終的な出力先。
	// Release()を持たないので、ComPtrでは管理できず、普通のポインタで持つ。
	// xAudio2_を解放すると、自動で無効になるので、自分でdeleteしない
	IXAudio2MasteringVoice* masterVoice_ = nullptr;

	// 読み込んだ音声データをまとめて保持(indexがそのままハンドルになる)
	std::vector<SoundData> soundDataContainer_;

	// ハンドルごとに、現在再生に使っているSourceVoiceを保持
	// (SourceVoice = 個々の音を鳴らすための入り口。まだ一度も鳴らしていないハンドルは、nullptr)
	std::vector<IXAudio2SourceVoice*> activeVoices_;

	// 内部の実読み込み処理(ファイルを開いて、PCMデータに変換し、SoundDataに詰めて返す)
	SoundData LoadAudioFile(const std::string& filePath);

	/// <summary>
	/// サウンドデータの解放(波形データのメモリを空にする。スライドのSoundUnloadに当たる)
	/// </summary>
	/// <param name="soundData">サウンドデータ</param>
	void Unload(SoundData* soundData);

};
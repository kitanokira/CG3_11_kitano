#include"SoundManager.h"
#include<cassert>
#include"Base/StringUtility.h"


/*
   Initialize()      XAudio2Create → CreateMasteringVoice          
   LoadWave()        ファイルを開く → データ読み込み → 閉じる → 返す 
   PlayWave()        SourceVoice生成 → バッファをセット → Start    
   ~SoundManager()   Voice破棄 → XAudio2解放 → 音声データ解放    

   ・wavを自分でパース(RIFF/fmt/data)せず、Media Foundationに読み込みを任せている(mp3も読める)
   ・ハンドルで音声を管理し、停止・一時停止・再開・ループ・音量・ピッチにも対応している
*/

std::unique_ptr<SoundManager> SoundManager::sInstance_ = nullptr;

SoundManager* SoundManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<SoundManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void SoundManager::Terminate() {
	sInstance_.reset();
}

//==================================================
// 終了：読み込んだ全音声データをまとめて解放
SoundManager::~SoundManager() {
	//再生に使っていた全SourceVoiceを破棄する(まだ一度も鳴らしていないハンドルは、nullptrなので飛ばす)
	for (auto& voice : activeVoices_) {
		if (voice != nullptr) {
			voice->DestroyVoice();
		}
	}

	// XAudio2を解放する
	// 再生中のデータを先に解放すると、異常停止する可能性があるため、
	// 必ずXAudio2自体のインスタンスを解放してから、全音声データを解放する
	//    (masterVoice_は、ここで自動的に無効になる。自分でdeleteしないこと)
	xAudio2_.Reset();

	//全音声データのメモリを解放する
	for (auto& soundData : soundDataContainer_) {
		Unload(&soundData);
	}
	soundDataContainer_.clear();

	//Media Foundationを終了する(Initializeで起動した分)
	[[maybe_unused]] HRESULT result = MFShutdown();
	assert(SUCCEEDED(result));
}

//==================================================
// XAudio2の初期化
void SoundManager::Initialize() {
	HRESULT result;

	//XAudio2エンジンのインスタンスを生成する(音を鳴らす仕組みの本体)
	result = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
	assert(SUCCEEDED(result));

	//マスターボイスを生成する(全ての音の出力先。どの音も、最終的に必ずここを通る)
	result = xAudio2_->CreateMasteringVoice(&masterVoice_);
	assert(SUCCEEDED(result));

	// Media Foundationを起動する(LoadAudioFileで、音声ファイルを読むために必要)
	// MFSTARTUP_NOSOCKET: ローカルファイルしか読まないので、ネットワーク(ソケット)用の初期化を省く
	result = MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET);
	assert(SUCCEEDED(result));
}

//==================================================
// 音声データを読み込み、ハンドル(index)を返す
// 読み込みは重い処理なので、ゲーム開始より前に、まとめて済ませておくこと
uint32_t SoundManager::LoadWave(const std::string& filePath) {

	// ファイルを読み込んで、PCMデータとフォーマットを取り出す
	SoundData soundData = LoadAudioFile(filePath);

	// 現在の要素数がそのまま新しいハンドル(index)になる(0, 1, 2... の順)
	uint32_t handle = static_cast<uint32_t>(soundDataContainer_.size());
	// std::moveで、波形データ(vector)をコピーせずに、コンテナへ移す
	soundDataContainer_.push_back(std::move(soundData));

	return handle;
}

//==================================================
// ハンドルを指定して再生する
void SoundManager::PlayWave(uint32_t soundHandle, bool loopFlag, float volume, float pitch, bool restart){
	// 存在チェック(範囲外のハンドルを指定したらassertで止める)
	assert(soundHandle < soundDataContainer_.size());

	//ループ回数の決定(true なら無限ループ、false なら1回だけ)
	UINT32 loopCount = loopFlag ? XAUDIO2_LOOP_INFINITE : 0;

	// すでに同じハンドルのSourceVoiceがあるか(= 一度でも鳴らしたことがあるか)チェック
	if (soundHandle < activeVoices_.size() && activeVoices_[soundHandle] != nullptr) {
		// BuffersQueued = 再生待ち(再生中を含む)のバッファの数。0なら、鳴り終わっている
		XAUDIO2_VOICE_STATE state;
		activeVoices_[soundHandle]->GetState(&state);
		if (state.BuffersQueued > 0) {
			if (!restart) {
				// まだ再生中(または一時停止中)なので、何もせず終了(多重再生を防止)
				return;
			}
			// 上書き: 止めてから、再生待ち(再生中を含む)のバッファを捨てる
			// - 止めてから捨てるので、鳴っている途中のバッファも消える(動いたまま Flush すると、今のバッファは残る)
			// - XAudio2 は、呼んだ順に処理するので、このあと Submit するバッファは捨てられない
			activeVoices_[soundHandle]->Stop();
			activeVoices_[soundHandle]->FlushSourceBuffers();
		}

		// 鳴り終わっている(または上で止めた)ので、同じVoiceを使い回して、最初から鳴らす(新しくVoiceを作らない)
		const SoundData& soundData = soundDataContainer_[soundHandle];
		XAUDIO2_BUFFER buf{};
		buf.pAudioData = soundData.buffer.data();
		buf.AudioBytes = soundData.bufferSize;
		buf.Flags = XAUDIO2_END_OF_STREAM;
		buf.LoopCount = loopCount;

		activeVoices_[soundHandle]->SetVolume(volume);
		activeVoices_[soundHandle]->SetFrequencyRatio(pitch);
		activeVoices_[soundHandle]->SubmitSourceBuffer(&buf);
		activeVoices_[soundHandle]->Start();
		return;
	}

	// ─── ここから下は、このハンドルを初めて鳴らすときの処理(スライドのSoundPlayWaveと同じ流れ) ───
	const SoundData& soundData = soundDataContainer_[soundHandle];

	HRESULT result;

	//波形フォーマットを元に、SourceVoiceを生成する
	IXAudio2SourceVoice* pSourceVoice = nullptr;//<<「個々の音1つ1つを鳴らすための入り口」
	result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.wfex);//「このフォーマットの音声を再生できるボイス」を作ってもらう
	assert(SUCCEEDED(result));

	//再生する波形データの設定
	XAUDIO2_BUFFER buf{};//<<「どのデータを、どれだけ再生するか」を指定するための構造体
	buf.pAudioData = soundData.buffer.data();//波形データの先頭アドレス
	buf.AudioBytes = soundData.bufferSize;//「このボイスに、このデータを流し込む」の準備
	buf.Flags = XAUDIO2_END_OF_STREAM;//「このバッファがデータの最後です」というフラグ
	buf.LoopCount = loopCount;

	//音量・ピッチを設定して、波形データを渡し(Submit)、再生を開始する(Start)
	pSourceVoice->SetVolume(volume);
	pSourceVoice->SetFrequencyRatio(pitch);
	result = pSourceVoice->SubmitSourceBuffer(&buf);
	result = pSourceVoice->Start();

	//このハンドルのVoiceとして覚えておく(停止・一時停止・再開や、次回の使い回しに使う)
	//    activeVoices_のサイズが足りなければ広げておく
	if (activeVoices_.size() <= soundHandle) {
		activeVoices_.resize(soundHandle + 1, nullptr);
	}
	activeVoices_[soundHandle] = pSourceVoice;
}

//=================================================
// ハンドルを指定して再生を停止する
// Pauseとの違い: 再生待ちのバッファも捨てるので、次にPlayWaveを呼ぶと、最初から鳴る
void SoundManager::StopWave(uint32_t soundHandle) {
	assert(soundHandle < soundDataContainer_.size());

	// このハンドルがまだ一度も再生されていない場合は何もしない
	if (soundHandle >= activeVoices_.size() || activeVoices_[soundHandle] == nullptr) {
		return;
	}

	// 再生を停止する
	activeVoices_[soundHandle]->Stop();

	// すでに送信済み(再生待ち)のバッファをクリアする(これで、BuffersQueuedが0になり、PlayWaveで鳴らし直せる)
	activeVoices_[soundHandle]->FlushSourceBuffers();
}

//==================================================
// ハンドルを指定して一時停止する
// Stopとの違い: バッファを捨てないので、ResumeWaveで、止まった位置から続きが鳴る
//   (一時停止中にPlayWaveを呼んでも、「再生待ちが残っている」ので、何も起きない。続きはResumeWaveで)
void SoundManager::PauseWave(uint32_t soundHandle) {
	assert(soundHandle < soundDataContainer_.size());

	// このハンドルがまだ一度も再生されていない場合は何もしない
	if (soundHandle >= activeVoices_.size() || activeVoices_[soundHandle] == nullptr) {
		return;
	}

	// 再生を止めるだけ(バッファは破棄しない)
	activeVoices_[soundHandle]->Stop();
}

//==================================================
// ハンドルを指定して一時停止中の再生を再開する
void SoundManager::ResumeWave(uint32_t soundHandle) {
	assert(soundHandle < soundDataContainer_.size());

	// このハンドルがまだ一度も再生されていない場合は何もしない
	if (soundHandle >= activeVoices_.size() || activeVoices_[soundHandle] == nullptr) {
		return;
	}

	// 止まっていた位置から再生を再開する
	activeVoices_[soundHandle]->Start();
}


/*=====================
privateな内部処理
======================*/

//==================================================
// 音声ファイル(.wav / .mp3 など)を読み込んでSoundDataとして返す
//
// 流れ:
//   パスをワイド文字に変換 → SourceReaderでファイルを開く → 出力形式を「PCM」に指定
//   →実際に決まったフォーマットを取得 → 末尾まで少しずつ読んで、1本のバッファに貯める
//   → SoundDataに詰めて返す
SoundData SoundManager::LoadAudioFile(const std::string& filePath) {
	// std::string(UTF-8) → std::wstring変換(Media FoundationはWパス)
	// 日本語などを含むパスも、正しく変換される
	std::wstring wFilePath = StringUtility::ConvertString(filePath);

	HRESULT hr;

	// SourceReader生成(ファイルを開いて、中身を順番に読み出せるオブジェクト)
	ComPtr<IMFSourceReader> pReader = nullptr;//「サンプル(音声データの一部)を順番に読み出せる」オブジェクト
	hr = MFCreateSourceReaderFromURL(wFilePath.c_str(), nullptr, &pReader);
	assert(SUCCEEDED(hr));

	//出力フォーマットをPCMに指定(「圧縮を解いた、生の波形データで読み出してほしい」とお願いする)
	ComPtr<IMFMediaType> pPCMType = nullptr;
	MFCreateMediaType(&pPCMType);
	pPCMType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	pPCMType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);

	hr = pReader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, pPCMType.Get());//DWORD(符号なし)を要求している
	assert(SUCCEEDED(hr));

	pReader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE);

	// 実際に決定されたフォーマット(チャンネル数・周波数など)を取得し、XAudio2用のWAVEFORMATEXに変換する
	//    (スライドでは、fmtチャンクから読んでいた部分に当たる)
	ComPtr<IMFMediaType> pActualType = nullptr;
	pReader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &pActualType);

	WAVEFORMATEX* pWfx = nullptr;
	UINT32 wfxSize = 0;
	MFCreateWaveFormatExFromMFMediaType(pActualType.Get(), &pWfx, &wfxSize);

	// デコード結果を貯めるバッファ(スライドでは、dataチャンクを読み込んでいた部分に当たる)
	//    メモリの確保・解放は、vectorが自動で行う(スライドのnew[] / delete[]は不要)
	std::vector<BYTE> pcmData;

	while (true) {//1回で全部読めないので、ループで少しずつ読み集める。
		DWORD flags = 0;
		ComPtr<IMFSample> pSample;
		hr = pReader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &flags, nullptr, &pSample);

		if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
			break;
		}
		if (!pSample) {
			continue;
		}

		ComPtr<IMFMediaBuffer> pBuffer;//1つの連続領域にまとめる
		pSample->ConvertToContiguousBuffer(&pBuffer);

		BYTE* pData = nullptr;
		DWORD len = 0;
		pBuffer->Lock(&pData, nullptr, &len);
		pcmData.insert(pcmData.end(), pData, pData + len);
		pBuffer->Unlock();

	}

	//SoundData形式に詰め替え(bufferはvectorなので、コピーせず中身を移すだけ)
	SoundData soundData{};
	soundData.wfex = *pWfx;
	soundData.bufferSize = static_cast<unsigned int>(pcmData.size());
	soundData.buffer = std::move(pcmData);

	// 後片付け(MFCreateWaveFormatExFromMFMediaTypeが確保したメモリは、CoTaskMemFreeで返す決まり)
	CoTaskMemFree(pWfx);

	return soundData;
}

//==================================================
// 1つの音声データを解放する(スライドのSoundUnloadに当たる)
void SoundManager::Unload(SoundData* soundData) {
	// バッファのメモリを解放(空のvectorとswapすると、確保していたメモリを、確実に手放せる)
	std::vector<BYTE>().swap(soundData->buffer);

	soundData->bufferSize = 0;
	soundData->wfex = {};
}

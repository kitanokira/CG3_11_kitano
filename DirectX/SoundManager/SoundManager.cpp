#include"SoundManager.h"
#include<cassert>


//==================================================
// 終了：読み込んだ全音声データをまとめて解放
SoundManager::~SoundManager() {
	// アクティブな全Voiceを破棄
	for (auto& voice : activeVoices_) {
		if (voice != nullptr) {
			voice->DestroyVoice();
		}
	}

	// XAudio2解放
	 // 再生中データを先に解放すると異常停止する可能性があるため、
	// 必ずXAudio2自体のインスタンスを解放してから、全音声データを解放する
	xAudio2_.Reset();

	for (auto& soundData : soundDataContainer_) {
		Unload(&soundData);
	}
	soundDataContainer_.clear();

	MFShutdown();
}

//==================================================
// XAudio2の初期化
void SoundManager::Initialize() {
	HRESULT result;
	//XAudioエンジンのインスタンスを生成
	result = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);
	assert(SUCCEEDED(result));

	// マスターボイスを生成
	result = xAudio2_->CreateMasteringVoice(&masterVoice_);
	assert(SUCCEEDED(result));

	result = MFStartup(MF_VERSION);
	assert(SUCCEEDED(result));
}

//==================================================
// 音声データを読み込み、ハンドル(index)を返す
uint32_t SoundManager::LoadWave(const std::string& filePath) {
	// 拡張子を取得(小文字化して判定)
	std::string ext;
	size_t dotPos = filePath.find_last_of('.');
	if (dotPos != std::string::npos) {
		ext = filePath.substr(dotPos + 1);
		for (auto& c : ext) c = static_cast<char>(tolower(c));
	}

	SoundData soundData{};
	// 実際のファイル読み込み・パース処理
	if (ext == "mp3") {
		soundData = LoadMp3File(filePath);
	}
	else {
		// デフォルトはwav扱い
		soundData = LoadWaveFile(filePath);
	}
	

	// 現在の要素数がそのまま新しいハンドル(index)になる
	uint32_t handle = static_cast<uint32_t>(soundDataContainer_.size());
	soundDataContainer_.push_back(soundData);

	return handle;
}

//==================================================
// ハンドルを指定して再生する
void SoundManager::PlayWave(uint32_t soundHandle, bool loopFlag, float volume, float pitch){
	// 存在チェック(範囲外のハンドルを指定したらassertで止める)
	assert(soundHandle < soundDataContainer_.size());

	// ループ回数の決定(true なら無限ループ、false なら1回だけ)
	UINT32 loopCount = loopFlag ? XAUDIO2_LOOP_INFINITE : 0;

	// すでに同じハンドルの音が再生中かチェック
	if (soundHandle < activeVoices_.size() && activeVoices_[soundHandle] != nullptr) {
		XAUDIO2_VOICE_STATE state;
		activeVoices_[soundHandle]->GetState(&state);
		if (state.BuffersQueued > 0) {
			// まだ再生中なので、何もせず終了(多重再生を防止)
			return;
		}

		// 再生が終わっているので、同じVoiceを使い回して再生し直す
		const SoundData& soundData = soundDataContainer_[soundHandle];
		XAUDIO2_BUFFER buf{};
		buf.pAudioData = soundData.pBuffer;
		buf.AudioBytes = soundData.bufferSize;
		buf.Flags = XAUDIO2_END_OF_STREAM;
		buf.LoopCount = loopCount;

		activeVoices_[soundHandle]->SetVolume(volume);
		activeVoices_[soundHandle]->SetFrequencyRatio(pitch);
		activeVoices_[soundHandle]->SubmitSourceBuffer(&buf);
		activeVoices_[soundHandle]->Start();
		return;
	}

	const SoundData& soundData = soundDataContainer_[soundHandle];

	HRESULT result;

	//波形フォーマットを先にSourceVoiceの生成
	IXAudio2SourceVoice* pSourceVoice = nullptr;//<<「個々の音1つ1つを鳴らすための入り口」
	result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.wfex);//「このフォーマットの音声を再生できるボイス」を作ってもらう
	assert(SUCCEEDED(result));

	//再生する波形データの設定
	XAUDIO2_BUFFER buf{};//<<「どのデータを、どれだけ再生するか」を指定するための構造体
	buf.pAudioData = soundData.pBuffer;//波形データの先頭アドレス
	buf.AudioBytes = soundData.bufferSize;//「このボイスに、このデータを流し込む」の準備
	buf.Flags = XAUDIO2_END_OF_STREAM;//「このバッファがデータの最後です」というフラグ
	buf.LoopCount = loopCount;

	//波形データの再生
	pSourceVoice->SetVolume(volume);
	pSourceVoice->SetFrequencyRatio(pitch);
	result = pSourceVoice->SubmitSourceBuffer(&buf);
	result = pSourceVoice->Start();

	// activeVoices_のサイズが足りなければ広げておく
	if (activeVoices_.size() <= soundHandle) {
		activeVoices_.resize(soundHandle + 1, nullptr);
	}
	activeVoices_[soundHandle] = pSourceVoice;
}

//================================================= 
// ハンドルを指定して再生を停止する
void SoundManager::StopWave(uint32_t soundHandle) {
	assert(soundHandle < soundDataContainer_.size());

	// このハンドルがまだ一度も再生されていない場合は何もしない
	if (soundHandle >= activeVoices_.size() || activeVoices_[soundHandle] == nullptr) {
		return;
	}

	// 再生を停止する
	activeVoices_[soundHandle]->Stop();

	// すでに送信済みのバッファをクリアする
	activeVoices_[soundHandle]->FlushSourceBuffers();
}

//==================================================
// ハンドルを指定して一時停止する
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
// .wavファイルを読み込んでSoundDataとして返す
SoundData SoundManager::LoadWaveFile(const std::string& filePath) {

	//-----ファイルオープン-----
	//ファイル入力ストリームのインスタンス
	std::ifstream file;
	//.wavファイルをバイナリモードで開く
	file.open(filePath, std::ios_base::binary);
	//ファイルオープン失敗を検出
	assert(file.is_open());

	//-----.wavデータ読み込み-----
	//RIFFヘッダ読み込み
	RiffHeader riff;
	file.read((char*)&riff, sizeof(riff));
	//ファイルがRIFFかチェック
	if (strncmp(riff.chunk.id, "RIFF", 4) != 0) {
		assert(0);
	}
	//ファイルがWAVEかチェック
	if (strncmp(riff.type, "WAVE", 4) != 0) {
		assert(0);
	}
	//Formatチャンクの読み込み
	FormatChunk format = {};
	//チャンクヘッダーの確認
	file.read((char*)&format, sizeof(ChunkHeader));
	if (strncmp(format.chunk.id, "fmt ", 4) != 0) {
		assert(0);
	}

	//チャンク本体の読み込み
	assert(format.chunk.size <= sizeof(format.fmt));
	file.read((char*)&format.fmt, format.chunk.size);

	//Dataチャンクの読み込み
	ChunkHeader data;
	file.read((char*)&data, sizeof(data));

	// "data"チャンクに出会うまで、未知のチャンク(JUNK, LIST, factなど)は全て読み飛ばす
	while (strncmp(data.id, "data", 4) != 0) {
		// 読み取り位置を、今のチャンクの終わりまで進める
		file.seekg(data.size, std::ios_base::cur);

		// 次のチャンクヘッダを読み込む
		file.read((char*)&data, sizeof(data));

		// ファイルの終端まで来てしまった場合は異常
		if (file.eof()) {
			assert(0);
		}
	}

	//Dataチャンクのデータ部(波形データ)の読み込み
	char* pBuffer = new char[data.size];
	file.read(pBuffer, data.size);
	//Waveファイルを閉じる
	file.close();

	//-----読み込んだ音声データをreurn
	//returnするための音声データ
	SoundData soundData = {};
	soundData.wfex = format.fmt;
	soundData.pBuffer = reinterpret_cast<BYTE*>(pBuffer);
	soundData.bufferSize = data.size;

	return soundData;
}

//==================================================
// .mp3ファイルを読み込んでSoundDataとして返す
SoundData SoundManager::LoadMp3File(const std::string& filePath) {
	// std::string → std::wstring変換(Media FoundationはWパス)
	std::wstring wFilePath(filePath.begin(), filePath.end());

	HRESULT hr;

	// SourceReader生成
	ComPtr<IMFSourceReader> pReader = nullptr;//「サンプル(音声データの一部)を順番に読み出せる」オブジェクト
	hr = MFCreateSourceReaderFromURL(wFilePath.c_str(), nullptr, &pReader);
	assert(SUCCEEDED(hr));

	// 出力フォーマットをPCMに指定
	ComPtr<IMFMediaType> pPCMType = nullptr;
	MFCreateMediaType(&pPCMType);
	pPCMType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	pPCMType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);

	hr = pReader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, pPCMType.Get());//DWORD(符号なし)を要求している
	assert(SUCCEEDED(hr));

	pReader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE);

	// 実際に決定されたフォーマットを取得
	ComPtr<IMFMediaType> pActualType = nullptr;
	pReader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &pActualType);

	WAVEFORMATEX* pWfx = nullptr;
	UINT32 wfxSize = 0;
	MFCreateWaveFormatExFromMFMediaType(pActualType.Get(), &pWfx, &wfxSize);

	// デコード結果を貯めるバッファ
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

	// SoundData形式に詰め替え(pBufferはWAVと同じくnew[]で持たせてUnloadと整合させる)
	SoundData soundData{};
	soundData.wfex = *pWfx;
	soundData.bufferSize = static_cast<unsigned int>(pcmData.size());
	soundData.pBuffer = new BYTE[pcmData.size()];
	memcpy(soundData.pBuffer, pcmData.data(), pcmData.size());

	// 後片付け
	CoTaskMemFree(pWfx);

	return soundData;
}

//==================================================
// 1つの音声データを解放する
void SoundManager::Unload(SoundData* soundData) {
	// バッファのメモリを解放
	delete[] soundData->pBuffer;

	soundData->pBuffer = nullptr;
	soundData->bufferSize = 0;
	soundData->wfex = {};
}

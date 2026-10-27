#include "GameAudio.h"

void GameAudio::LoadAll() {
	// ※ 音のファイルができた行から、コメントを外すこと
	//   (読み込んでいないIDを鳴らそうとしても、PlaySE / PlayBGM は何もしないので落ちない)

	// ===== BGM =====
	sounds_[SoundID::BGM_Title]  = Engine::LoadSound("AL4_Game1/Resources/Sound/BGM/titleBGM.mp3");
	sounds_[SoundID::BGM_Play]   = Engine::LoadSound("AL4_Game1/Resources/Sound/BGM/playBGM.mp3");
	sounds_[SoundID::BGM_Result] = Engine::LoadSound("AL4_Game1/Resources/Sound/BGM/resultBGM.mp3");

	// ===== SE =====
	sounds_[SoundID::SE_Select]      = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Select.mp3");
	sounds_[SoundID::SE_Count]       = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Count.mp3");
	sounds_[SoundID::SE_Start]       = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Start.mp3");
	sounds_[SoundID::SE_Finish]      = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Finish.mp3");
	sounds_[SoundID::SE_Catch]       = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Catch.mp3");
	sounds_[SoundID::SE_Fever]       = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Fever.mp3");
	sounds_[SoundID::SE_SpawnGolden] = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_SpwanGolden.mp3");
	sounds_[SoundID::SE_Rotten]      = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Rotten.mp3");
	sounds_[SoundID::SE_Warning]     = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/SE_Warning.mp3");
	// SE_Stomp、SE_Jump は、素材ができてから
	// sounds_[SoundID::SE_Stomp]  = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/Stomp.wav");
	// sounds_[SoundID::SE_Jump]   = Engine::LoadSound("AL4_Game1/Resources/Sound/SE/Jump.wav");
}

void GameAudio::PlaySE(SoundID id, float volume) {
	const auto it = sounds_.find(id);
	if (it == sounds_.end()) {
		return; // まだ読み込んでいない音は、落とさずに無視する
	}
	Engine::PlayAudio(it->second, false, volume);
}

void GameAudio::PlayBGM(SoundID id, float volume) {
	const auto it = sounds_.find(id);
	if (it == sounds_.end()) {
		return;
	}

	// すでに同じ曲が鳴っているなら、何もしない(毎フレーム呼んでも、頭から鳴り直さない)
	if (isBGMPlaying_ && currentBGM_ == id) {
		return;
	}

	// 別の曲が鳴っていたら、止める
	StopBGM();

	Engine::PlayAudio(it->second, true, volume);
	currentBGM_ = id;
	isBGMPlaying_ = true;
}

void GameAudio::StopBGM() {
	if (!isBGMPlaying_) {
		return;
	}
	Engine::StopAudio(sounds_.at(currentBGM_));
	isBGMPlaying_ = false;
}

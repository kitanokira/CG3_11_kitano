#include "GameAssets.h"
#include "../GameConfig.h"
#include <Engine.h>
#include "Audio/SoundManager.h"
#include <array>
#include <cassert>

namespace {
	// ファイルを、どのフォルダから探すか
	// - Engine: エンジン共有の Engine/Resources/(GetEngineResourcePath)
	// - Game:   このゲームの AL4_Game2/Asset/(GetAssetPath)
	enum class Root {
		Engine, Game
	};

	// フォルダの種類と、そのフォルダからの場所から、本当のパスを作る
	// - 例: (Engine, "3D/plane.obj")        → "Engine/Resources/3D/plane.obj"
	// - 例: (Game, "Model/Boat/boat.obj")   → "AL4_Game2/Asset/Model/Boat/boat.obj"
	std::string MakePath(Root root, const char* relativePath) {
		if (root == Root::Engine) {
			return GetEngineResourcePath(relativePath);
		}
		return GetAssetPath(relativePath);
	}

	// 登録表の1行
	struct ModelEntry {
		ModelId id;         // 呼び名
		Root root;          // どのフォルダから探すか
		const char* path;   // そのフォルダからの場所
	};
	struct TextureEntry {
		TextureId id;
		Root root;
		const char* path;
		bool isSRGB;        // 色の画像は true。法線マップのような「数値の画像」は false
	};
	struct SoundEntry {
		SoundId id;
		Root root;
		const char* path;
	};

	// ── 登録表 ──
	// - アセットを足すときは、ここに1行足す(enum にも1つ足す)
	// - 書き忘れると、LoadAll の最後の確認で assert が止める
	const ModelEntry kModels[] = {
		{ ModelId::Boat,       Root::Game,   "Model/Boat/boat.obj" },
		{ ModelId::Cannon,     Root::Game,   "Model/Cannon/cannon.obj" },
		{ ModelId::Fish,       Root::Game,   "Model/Fish/fish.obj" },
		{ ModelId::Bubble,     Root::Game,   "Model/Bubble/bubble.obj" },
		{ ModelId::Circle,     Root::Game,   "Model/Circle/circle.obj" },
		{ ModelId::Square,     Root::Game,   "Model/Square/square.obj" },
		{ ModelId::Rock,       Root::Game,   "Model/Rock/rock.obj" },
		{ ModelId::WaterPlane, Root::Engine, "3D/plane.obj" },
	};

	const TextureEntry kTextures[] = {
		{ TextureId::WaterNormal,   Root::Engine, "2D/water_normal.png",            false },
		{ TextureId::SkyBackground, Root::Engine, "2D/sky_background.png",          true },
		{ TextureId::BossHpFrame,   Root::Game,   "Texture/UI/boss_hp_frame.png",   true },
		{ TextureId::BossHpFill,    Root::Game,   "Texture/UI/boss_hp_fill.png",    true },
		{ TextureId::PlayerHpFrame, Root::Game,   "Texture/UI/player_hp_frame.png", true },
		{ TextureId::PlayerHpFill,  Root::Game,   "Texture/UI/player_hp_fill.png",  true },
		{ TextureId::PlayerHpLabel, Root::Game,   "Texture/UI/player_hp_label.png", true },
		{ TextureId::NeedleFrame,   Root::Game,   "Texture/UI/needle_frame.png",    true },
		{ TextureId::NeedleFill,    Root::Game,   "Texture/UI/needle_fill.png",     true },
		{ TextureId::TitleLogo,     Root::Game,   "Texture/UI/title_logo.png",      true },
		{ TextureId::TitleBubble,   Root::Game,   "Texture/UI/title_bubble.png",    true },
		{ TextureId::ButtonStart,   Root::Game,   "Texture/UI/button_start.png",    true },
		{ TextureId::ButtonTitle,   Root::Game,   "Texture/UI/button_title.png",    true },
		{ TextureId::IconMouseLeft,  Root::Game,  "Texture/UI/icon_mouse_left.png",  true },
		{ TextureId::IconMouseRight, Root::Game,  "Texture/UI/icon_mouse_right.png", true },
		{ TextureId::IconPadZr,      Root::Game,  "Texture/UI/icon_pad_zr.png",      true },
		{ TextureId::IconPadA,       Root::Game,  "Texture/UI/icon_pad_a.png",       true },
		{ TextureId::TextBubbleShot, Root::Game,  "Texture/UI/text_bubble_shot.png", true },
		{ TextureId::TextNeedleShot, Root::Game,  "Texture/UI/text_needle_shot.png", true },
		{ TextureId::CounterLabel,  Root::Game,    "Texture/UI/counter_label.png",   true },
		{ TextureId::CounterDigits,  Root::Game,  "Texture/UI/counter_digits.png",   true },
		{ TextureId::ChainLabel,     Root::Game,  "Texture/UI/chain_label.png",      true },
		{ TextureId::ClearLogo,      Root::Game,  "Texture/UI/clear_logo.png",       true },
		{ TextureId::GameOverLogo,   Root::Game,  "Texture/UI/gameover_logo.png",    true },
		{ TextureId::SunsetSky,      Root::Game,  "Texture/sunset.png",              true },
	};

	const SoundEntry kSounds[] = {
		{ SoundId::BgmTitle,    Root::Game, "BGM/BGM_Title.mp3" },
		{ SoundId::BgmGamePlay, Root::Game, "BGM/BGM_GamePlay.mp3" },
		{ SoundId::BgmClear,    Root::Game, "BGM/BGM_Clear.mp3" },
		{ SoundId::BgmGameOver, Root::Game, "BGM/BGM_GameOver.mp3" },
	};

	// ── 読み込んだものの置き場所 ──
	// - 呼び名の番号(Boat = 0, Cannon = 1, …)を、そのまま配列の番号に使う
	// - 配列の大きさ = 呼び名の数(Count の番号 = それより前にある呼び名の数。例: ModelId::Count = 7)
	constexpr size_t kModelCount = static_cast<size_t>(ModelId::Count);
	constexpr size_t kTextureCount = static_cast<size_t>(TextureId::Count);
	constexpr size_t kSoundCount = static_cast<size_t>(SoundId::Count);
	constexpr uint32_t kNotLoaded = UINT32_MAX;   // まだ読み込んでいない画像・音の印

	std::array<ObjModel*, kModelCount> sModels = {};   // 全部 nullptr から始まる
	std::array<uint32_t, kTextureCount> sTextures = {};
	std::array<uint32_t, kSoundCount> sSounds = {};
	bool sIsLoaded = false;

	// 呼び名 → 配列の番号
	// - enum class は勝手に数に変わらないので、static_cast で数にする
	// - 例: ModelId::Boat → 0、TextureId::NeedleFill → 8
	// - template なので、ModelId にも TextureId にも使える
	template <class Id>
	size_t ToIndex(Id id) {
		return static_cast<size_t>(id);
	}
}

void GameAssets::LoadAll() {
	assert(!sIsLoaded && "GameAssets::LoadAll は、1回だけ呼ぶ");

	// モデル
	for (const ModelEntry& entry : kModels) {
		sModels[ToIndex(entry.id)] = ModelManager::LoadModel(MakePath(entry.root, entry.path));
	}

	// 画像
	// - 先に全部を「まだ」の印にしておく(ハンドルは 0 も正しい値なので、0 では書き忘れが分からない)
	sTextures.fill(kNotLoaded);
	for (const TextureEntry& entry : kTextures) {
		sTextures[ToIndex(entry.id)] = static_cast<uint32_t>(Engine::LoadTexture(MakePath(entry.root, entry.path), entry.isSRGB));
	}

	// 音
	// - 画像と同じく、先に全部を「まだ」の印にしておく(音のハンドルも 0 から配られる)
	sSounds.fill(kNotLoaded);
	for (const SoundEntry& entry : kSounds) {
		sSounds[ToIndex(entry.id)] = SoundManager::Load(MakePath(entry.root, entry.path));
	}

	// 書き忘れの確認
	// - enum に足したのに、登録表に書き忘れた呼び名があれば、ここで止まる
	for ([[maybe_unused]] ObjModel* model : sModels) {
		assert(model != nullptr && "GameAssets: 登録表に書き忘れたモデルがある");
	}
	for ([[maybe_unused]] uint32_t texture : sTextures) {
		assert(texture != kNotLoaded && "GameAssets: 登録表に書き忘れた画像がある");
	}
	for ([[maybe_unused]] uint32_t sound : sSounds) {
		assert(sound != kNotLoaded && "GameAssets: 登録表に書き忘れた音がある");
	}

	sIsLoaded = true;
}

ObjModel* GameAssets::GetModel(ModelId id) {
	assert(sIsLoaded && "GameAssets::LoadAll を先に呼ぶ");
	return sModels[ToIndex(id)];
}

uint32_t GameAssets::GetTexture(TextureId id) {
	assert(sIsLoaded && "GameAssets::LoadAll を先に呼ぶ");
	return sTextures[ToIndex(id)];
}

uint32_t GameAssets::GetSound(SoundId id) {
	assert(sIsLoaded && "GameAssets::LoadAll を先に呼ぶ");
	return sSounds[ToIndex(id)];
}

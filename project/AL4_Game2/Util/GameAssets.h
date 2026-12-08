#pragma once
#include <cstdint>

class ObjModel;

// ゲームで使うアセット(モデル・画像)の呼び名
// - 足すときは、ここに1つ足して、GameAssets.cpp の登録表にも1行足す
// - Count は「数」を表す印。いつも最後に置く(アセットではない)
enum class ModelId {
	Boat,         // 小舟(プレイヤー)
	Cannon,       // 大砲
	Fish,         // 魚(通常敵。ボスも今はこれを大きくして使う)
	Bubble,       // 泡(泡・泡弾・針・水の弾で共有)
	Circle,       // 範囲の表示の円
	Square,       // 範囲の表示の帯
	Rock,         // 動ける範囲の周りの岩
	WaterPlane,   // 海面の板
	Count
};

enum class TextureId {
	WaterNormal,     // 水の法線マップ(波の模様)
	SkyBackground,   // 空(水面の映り込みにも使う)
	BossHpFrame,     // ボスの HP の枠
	BossHpFill,      // ボスの HP の中身
	PlayerHpFrame,   // プレイヤーの HP の枠
	PlayerHpFill,    // プレイヤーの HP の中身
	PlayerHpLabel,   // 「HP」の文字
	NeedleFrame,     // 針のインターバルの枠
	NeedleFill,      // 針のインターバルの中身
	TitleLogo,       // タイトルのロゴ(文字だけ)
	TitleBubble,     // タイトルの泡(1個。これを何個も並べて動かす)
	ButtonStart,     // 「START」のボタン
	ButtonTitle,     // 「BACK TO TITLE」のボタン
	IconMouseLeft,   // マウスの左ボタン
	IconMouseRight,  // マウスの右ボタン
	IconPadZr,       // パッドの ZR
	IconPadA,        // パッドの A
	TextBubbleShot,  // 「泡を撃つ」
	TextNeedleShot,  // 「針で割る」
	CounterLabel,    //目標数:
	CounterDigits,   //数字の並んだ画像
	ChainLabel,      // 「連鎖!」の文字(連鎖数の表示)
	ClearLogo,       // 「ゲームクリア!」のロゴ(リザルト)
	GameOverLogo,    // 「ゲームオーバー」のロゴ(リザルト)
	SunsetSky,       // 夕焼けの空(ゲームオーバーの背景。水面の映り込みにも使う)
	Count
};

// 音の呼び名
enum class SoundId {
	BgmTitle,      // タイトル
	BgmGamePlay,   // ゲーム中
	BgmClear,      // クリア
	BgmGameOver,   // ゲームオーバー

	// 効果音(SE)
	SeDecision,          // 決定(タイトル・リザルトでボタンを押したとき)
	SeBubbleShot,        // 泡弾を撃った
	SeNeedle,            // 針を撃った
	SeNeedleReady,       // 針のクールタイムが終わって、また撃てるようになった
	SeCatch,             // 泡弾が魚を閉じ込めた
	SeBubblePop,         // 泡が割れた(爆発)
	SePlayerTakeDamage,  // プレイヤーがダメージを受けた
	SeBossAppearance,    // ボスが出てきた
	SeBossHit,           // 爆発がボスに当たった
	SeBossHitBubble,     // 泡弾がボスに当たって、はじかれた(ボスは閉じ込められない)
	SeBossCharge,        // ボスの突進の構え
	SeBossRush,          // ボスの突進
	SeBossBullet,        // ボスが水の弾を撃った
	Count
};

// ゲームのアセットを、起動時にまとめて読み込み、呼び名で取り出す。
// - 読み込むのはエンジンの Manager(ModelManager / TextureManager / SoundManager)。ここは、返ってきたものを呼び名で並べておくだけ
// - LoadAll は、最初のシーンを作る前に1回だけ呼ぶ(AL4Game2::Start)
// - 取り出すときは、パスを書かずに、呼び名だけを書く
namespace GameAssets {

	// 登録表にあるものを、全部読み込む(起動時に1回だけ)
	void LoadAll();

	// 読み込み済みのモデルを取り出す
	ObjModel* GetModel(ModelId id);

	// 読み込み済みの画像のハンドルを取り出す
	uint32_t GetTexture(TextureId id);

	// 読み込み済みの音のハンドルを取り出す
	// - copyIndex: 同じ音を何個か読み込んだとき(登録表の copies)の、何個目か。ふつうは書かない(0 = 1個目)
	uint32_t GetSound(SoundId id, uint32_t copyIndex = 0);

	// 同じ音を、いくつ読み込んだか(登録表の copies。書かなければ 1)
	uint32_t GetSoundCopyCount(SoundId id);

} // namespace GameAssets

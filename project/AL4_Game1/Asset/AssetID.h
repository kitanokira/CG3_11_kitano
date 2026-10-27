#pragma once

// 素材を「名前(ID)」で指定するための一覧
// 素材を増やすときは、ここにIDを足して、LoadAll() に読み込みを足す

enum class TextureID {
	Numbers, // 数字 0~9 を横に並べた画像(1マス 128x128)
	Plus,    // 「＋」の記号(128x128。スコアの飛び出し用)

	Start,      // 「START!」(1024x256)
	Finish,     // 「FINISH!」(1024x256)
	Restart,    // 「RETRY」(512x128。リザルトのメニュー)
	ToTitle,    // 「TITLE」(512x128。リザルトのメニュー)
	ScoreLabel, // 「SCORE」(512x128)

	GaugeFrame, // ダッシュのゲージの枠(640x72)
	GaugeFill,  // ダッシュのゲージの中身(616x48。白い絵。色はコードで付ける)

	RunIcon,    // ダッシュのアイコン(256x256)
	KeyA,       // 「A」のキー(128x128)
	KeyD,       // 「D」のキー(128x128)
	KeySpace,   // 「SPACE」のキー(512x128)
	KeyEnter,   // 「ENTER」のキー(170x170)

	TitleLogo,  // タイトルのロゴ(1536x512)
	TitleStart, // 「はじめる」(512x128。タイトルのメニュー)
	TitleHowTo, // 「せつめい」(512x128。タイトルのメニュー)

	HowTo1,     // 説明の1枚目: 操作(1280x720)
    HowTo2,     // 説明の2枚目: 遊び方(1280x720)

	Sparkle,    //キラキラ(128x128)
	Dust,       //煙(128x128)
	FeverFrame
};

enum class ModelID {
	NormalApple,
	RottenApple,
	GoldenApple,
	Player,      // プレイヤーの体(高さ 2.0、中心が原点)
	Basket,      // プレイヤーが持つカゴ(横 0.7、高さ 0.67、奥行き 1.03。中心が原点)
	Ground,      // 地面
	Sky,         // 天球(半径 70。面が内向き。中心が原点)
};

enum class SoundID {
	// ----- BGM -----
	BGM_Title,
	BGM_Play,
	BGM_Result,

	// ----- SE -----
	SE_Select,   // タイトル・リザルトの決定
	SE_Count,    // カウントダウン(3,2,1)
	SE_Start,    // GO!(プレイ開始)
	SE_Finish,   // FINISH
	SE_Catch,    // リンゴを受けた
	SE_Fever,        // 金のリンゴを受けた(フィーバー開始)
	SE_SpawnGolden,  // 金のリンゴが出現した
	SE_Rotten,   // 腐ったリンゴを受けた
	SE_Warning,  // 残り時間が少ない(残り10秒から、1秒ごと)
	SE_Stomp,    // リンゴを踏んだ
	SE_Jump,     // ジャンプ
};

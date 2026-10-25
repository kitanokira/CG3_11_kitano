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
};

enum class ModelID {
	NormalApple,
	RottenApple,
	GoldenApple,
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
	SE_Golden,   // 金のリンゴを受けた(フィーバー開始)
	SE_Rotten,   // 腐ったリンゴを受けた
	SE_Stomp,    // リンゴを踏んだ
	SE_Jump,     // ジャンプ
};

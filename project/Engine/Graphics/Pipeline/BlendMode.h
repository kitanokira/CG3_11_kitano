#pragma once

// ブレンドモード(PipelineManager.h から移した。中身は、そのまま)
enum BlendMode {
	//ブレンドなし
	kBlendModeNone,
	//通常αブレンド
	kBlendModeNormal,
	//加算
	kBlendModeAdd,
	//減算
	kBlendModeSubtract,
	//乗算
	kBlendModeMultiply,
	//スクリーン
	kBlendModeScreen,
	// ブレンドモードの種類数。
	// 配列サイズやPSO作成ループに使用する。
	// 実際のブレンドモードとしては使用しない。
	//個数用(利用してはいけない)
	kCountOfBlendMode,
};

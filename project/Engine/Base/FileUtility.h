#pragma once
#include <string>

/// <summary>
/// 文字列(テキスト)の、ファイルへの書き出しと、読み込み
/// 設定ファイル(JSONなど)の保存・読み込みで共通に使う。失敗しても止まらず、false を返す(理由は、ログに出す)
/// パスは、作業フォルダ(実行時の基準の場所)からの相対パスでもよい(例: "Data/particles.json")
/// </summary>
namespace FileUtility {

	/// <summary>
	/// 文字列を、ファイルに書き出す(同じ名前のファイルは、上書きする)
	/// 保存先のフォルダがなければ、フォルダごと作る
	/// </summary>
	/// <returns>書けたら true</returns>
	bool SaveTextFile(const std::string& path, const std::string& text);

	/// <summary>
	/// ファイルの中身を、文字列として読み込む
	/// </summary>
	/// <param name="outText">読み込んだ中身(失敗したときは、変更しない)</param>
	/// <returns>読めたら true。ファイルがない・開けない場合は false</returns>
	bool LoadTextFile(const std::string& path, std::string& outText);

}

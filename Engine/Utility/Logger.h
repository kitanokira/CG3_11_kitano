#pragma once
#include <string>

// ログ出力
namespace Logger {
	// コンソール・ログファイル・デバッグ出力にメッセージを出力する
	void Log(const std::string& message);
}

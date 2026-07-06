#include "StringUtil.h"
#include <Windows.h>
#include <iostream>

void Log(const std::string& message) {
	std::cout << message << std::endl;

    //現在時間を取得する
    std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    //ログファイルの名前にコンマ何秒いらないので、時間を削って秒にする
    std::chrono::time_point < std::chrono::system_clock, std::chrono::seconds>
        nowSeconds = std::chrono::time_point_cast<std::chrono::seconds>(now);
    //日本時間(PCの設定時間)に変換
    std::chrono::zoned_time localTime{ std::chrono::current_zone(),nowSeconds };
    //formatを使って、年月日_時分秒の文字列に変換する
    std::string dateString = std::format("{:%Y%m%d_%H%M%S}", localTime);
    //時間を使ってファイル名を決定
    std::string logFilePath = std::string("logs/") + dateString + ".log";
    //ファイルを使って書き込み準備
    std::ofstream logStream(logFilePath,std::ios::app);

    if (logStream) {
        logStream << message << std::endl;
    }

	OutputDebugStringA(message.c_str());
}

void Log(const std::wstring& message) {
	//wstring->stringへ変換して、
	//stringの方のLog関数を呼ぶ
	Log(ConvertString(message));
}

std::wstring ConvertString(const std::string& str) {
    if (str.empty()) {
        return std::wstring();
    }

    auto sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), NULL, 0);
    if (sizeNeeded == 0) {
        return std::wstring();
    }

    std::wstring result(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), &result[0], sizeNeeded);
    return result;
}

std::string ConvertString(const std::wstring& str) {
    if (str.empty()) {
        return std::string();
    }

    auto sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, str.data(), (int)str.size(), NULL, 0, NULL, NULL);
    if (sizeNeeded == 0) {
        return std::string();
    }

    std::string result(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, str.data(), (int)str.size(), result.data(), sizeNeeded, NULL, NULL);
    return result;
}
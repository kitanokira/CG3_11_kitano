#pragma once
#include <string>
#include<format>//文字列のフォーマットを行うためのライブラリー
#include<filesystem>//ファイルやディレクトリに関する操作を行うライブラリー
#include<fstream>//ファイルに読み書きを行うライブラリー
#include<chrono>//時間を扱うライブラリー

void Log(const std::string& message);

void Log(const std::wstring& message);

//string->wstring
std::wstring ConvertString(const std::string& str);
//wstring->string
std::string ConvertString(const std::wstring& str);

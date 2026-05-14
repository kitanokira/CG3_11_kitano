#include "StringUtil.h"
#include <Windows.h>
#include <iostream>

void Log(const std::string& message) {

	OutputDebugStringA(message.c_str());
}

void Log(const std::wstring& message) {
	//wstring->stringへ変換して、
	//stringの方のLog関数を呼ぶ
	Log(ConvertString(message));
}
#pragma once
#include "../DirectXCommon.h"
#include <dxcapi.h>
#include <string>

#pragma comment(lib,"dxcompiler.lib")
class DXCManager
{
public:
	DXCManager();
	~DXCManager();

	IDxcBlob* CompileShader(
		const std::wstring& filePath,
		const wchar_t* profile
	);

private:

	//生成したもの(後でちゃんとRelease)
	//dxcCompilerの初期化
	IDxcUtils* dxcUtils_ = nullptr;
	IDxcCompiler3* dxcCompiler_ = nullptr;

	//現時点ではincludeしないが、includeに対応するための設定を行っておく
	IDxcIncludeHandler* includeHandler_ = nullptr;

};


#pragma once
#include "../DirectXCommon.h"
#include <dxcapi.h>
#include <string>
#include <wrl.h>   

#pragma comment(lib,"dxcompiler.lib")
class DXCManager
{
public:
	DXCManager();
	~DXCManager();

	Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(
		const std::wstring& filePath,
		const wchar_t* profile
	);

private:

	//生成したもの(後でちゃんとRelease)
	//dxcCompilerの初期化
	Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
	Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;

	//現時点ではincludeしないが、includeに対応するための設定を行っておく
	Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;

};


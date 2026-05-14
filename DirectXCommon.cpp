#include"DirectXCommon.h"
#include "StringUtil.h"

//コンストラクタ
DirectXCommon::DirectXCommon() {
	
	// DirectX初期化
	D3DInitializer();
	
}

//デストラクタ
DirectXCommon::~DirectXCommon() {
	finalize();
}

//D3Dの初期化
void DirectXCommon::D3DInitializer() {
	/*=====================
	DXGIファクトリーの生成
	======================*/
	//HRESULTはWindows系のエラーコードであり、
	//関数成功したかどうかをSUCCEEDEDマクロで判定できる
	HRESULT hr = CreateDXGIFactory(IID_PPV_ARGS(&dxgiFactory_));
	//初期化の根本的な部分でエラーが出た場合はプログラムが間違っているのか、どうにも
	//できない状態なので,assertで止める
	assert(SUCCEEDED(hr));

	/*=========================
	使用するアダプタ(GOU)を決定する
	=========================*/
	//使用するアダプタ用の変数。最初にnullptrを入れておく
	IDXGIAdapter4* useAdapter = nullptr;
	//良い順にアダプタをを頼む
	for (UINT i = 0; dxgiFactory_->EnumAdapterByGpuPreference(i,
		DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&useAdapter)) !=
		DXGI_ERROR_NOT_FOUND; ++i) {
		//アダプターの情報を取得する
		DXGI_ADAPTER_DESC3 adapterDesc{};
		hr = useAdapter->GetDesc3(&adapterDesc);
		assert(SUCCEEDED(hr));//取得できないのは一大事
		//ソフトウェアアダプタでなければ採用
		if (!(adapterDesc.Flags & DXGI_ADAPTER_FLAG3_SOFTWARE)) {
			//採用したアダプタの情報をログに出力。wstringの方なので注意
			Log(ConvertString(std::format(L"Use Adapter:{}\n", adapterDesc.Description)));
			break;
		}

		//ソフトウェアアダプタの場合は見えなかったことにする
		useAdapter = nullptr;
	}
	//適切なアダプタが見つからなかったので起動できない
	assert(useAdapter != nullptr);

	/*===============
	D3D12Deviceの生成
	================*/
	//技能レベルとログ出力用の文字列
	D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_12_2,
		D3D_FEATURE_LEVEL_12_1,
		D3D_FEATURE_LEVEL_12_0,
	};
	const char* featureLevelStrings[] = {
		"12.2",
		"12.1",
		"12.0"
	};
	//高い順に生成できるか試していく
	for (size_t i = 0; i < _countof(featureLevels); ++i) {
		//採用したアダプタでデバイスを生成
		hr = D3D12CreateDevice(useAdapter, featureLevels[i], IID_PPV_ARGS(&device_));
		//指定した機能レベルでデバイスが生成できたかを確認
		if (SUCCEEDED(hr)) {
			//生成できたのでログ出力を行ってループを抜ける
			Log(std::format("Featurelevel :{}\n", featureLevelStrings[i]));
			break;
		}
	}

	//ここでアダプタを解放する
	if (useAdapter) {
		useAdapter->Release();
		useAdapter = nullptr;
	}

	//デバイス生成が上手くいかなかったので起動できない
	assert(device_ != nullptr);
	Log("Complete create D3D12Device!!!\n");//初期化完了のログを出力

}

//finalize処理 リソースの解放
void DirectXCommon::finalize() {

	// 6. 基盤系（最後！）
	//DeviceのRelease
	if (device_) {
		device_->Release();
	}
	//DxgiFactoryのRelease
	if (dxgiFactory_) {
		dxgiFactory_->Release();
	}
}
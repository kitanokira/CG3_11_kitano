#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include<cassert>

#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")

class DirectXCommon
{
public:

    //D3DInitializerだけ起動してDirectXを初期化する
    DirectXCommon();
    ~DirectXCommon();

    //DirectXの細かい設定　3DInitializerのぞく
    void Initializer(HWND& hwnd);

    
private:

    void  D3DInitializer();
    

    //終了時のコマンド
    void finalize();
    /*==========
    メンバー変数
    ============*/
#pragma region メンバー変数
    //deviceを生成
    ID3D12Device* device_ = nullptr;
    IDXGIFactory7* dxgiFactory_ = nullptr;

   
   
};

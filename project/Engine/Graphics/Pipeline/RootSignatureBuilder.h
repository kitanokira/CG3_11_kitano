#pragma once
#include <d3d12.h>
#include <vector>
#include "Base/ComPtr.h"

/// <summary>
/// ルートシグネチャ(シェーダーに渡す資源の並び)を、1つずつ足して作る道具
/// 足した順番が、そのままルートパラメーターの番号(SetGraphicsRoot〜の第1引数)になる
/// Add〜 / Use〜 は、覚えておくだけ。実際に作るのは Build()
/// 使用例:
///   RootSignatureBuilder b;
///   b.AddCBV(0, D3D12_SHADER_VISIBILITY_PIXEL)       // [0] PSのb0
///    .AddSRVTable(0, D3D12_SHADER_VISIBILITY_PIXEL)  // [1] PSのt0
///    .UseLinearWrapSampler(0);                        // 静的サンプラー s0
///   auto rootSignature = b.Build(device);
/// </summary>
class RootSignatureBuilder {
public:
	/// <summary>定数バッファ(CBV)を1つ足す</summary>
	/// <param name="shaderRegister">HLSLのb○○の番号</param>
	/// <param name="visibility">どのシェーダーに見せるか</param>
	RootSignatureBuilder& AddCBV(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility);

	/// <summary>SRVのテーブルを1つ足す(テクスチャやStructuredBuffer。1個ぶん)</summary>
	/// <param name="shaderRegister">HLSLのt○○の番号</param>
	/// <param name="visibility">どのシェーダーに見せるか</param>
	RootSignatureBuilder& AddSRVTable(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility);

	/// <summary>静的サンプラーを足す(バイリニア・Wrap。PixelShaderで使う)</summary>
	/// <param name="shaderRegister">HLSLのs○○の番号</param>
	RootSignatureBuilder& UseLinearWrapSampler(UINT shaderRegister);

	/// <summary>静的サンプラーを足す(バイリニア。横(U)と縦(V)の端の扱いを、別々に指定できる)</summary>
	/// <param name="shaderRegister">HLSLのs○○の番号</param>
	/// <param name="addressU">横の0~1の範囲外の扱い(WRAP=繰り返す / CLAMP=端の色を伸ばす)</param>
	/// <param name="addressV">縦の0~1の範囲外の扱い</param>
	RootSignatureBuilder& UseLinearSampler(UINT shaderRegister,
		D3D12_TEXTURE_ADDRESS_MODE addressU, D3D12_TEXTURE_ADDRESS_MODE addressV);

	/// <summary>足した内容から、ルートシグネチャを作る</summary>
	ComPtr<ID3D12RootSignature> Build(ID3D12Device* device) const;

private:
	// 受付表の1行ぶんのメモ
	struct Param {
		D3D12_ROOT_PARAMETER_TYPE type;       // 種類(CBVか、テーブルか)
		UINT shaderRegister;                  // HLSLのb0 / t0の「0」
		D3D12_SHADER_VISIBILITY visibility;   // どのシェーダーに見せるか
	};
	std::vector<Param> params_;   // 足した順に入れる(添字がスロット番号)

	bool useSampler_ = false;     // 静的サンプラーを使うか
	UINT samplerRegister_ = 0;    // HLSLのs0の「0」
	D3D12_TEXTURE_ADDRESS_MODE samplerAddressU_ = D3D12_TEXTURE_ADDRESS_MODE_WRAP;   // 横の範囲外の扱い
	D3D12_TEXTURE_ADDRESS_MODE samplerAddressV_ = D3D12_TEXTURE_ADDRESS_MODE_WRAP;   // 縦の範囲外の扱い
};

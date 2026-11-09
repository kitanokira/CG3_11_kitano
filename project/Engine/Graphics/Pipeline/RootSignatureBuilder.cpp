#include "RootSignatureBuilder.h"
#include "Base/Logger.h"
#include <cassert>

RootSignatureBuilder& RootSignatureBuilder::AddCBV(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility) {
	params_.push_back({ D3D12_ROOT_PARAMETER_TYPE_CBV, shaderRegister, visibility });
	return *this;
}

RootSignatureBuilder& RootSignatureBuilder::AddSRVTable(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility) {
	params_.push_back({ D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE, shaderRegister, visibility });
	return *this;
}

RootSignatureBuilder& RootSignatureBuilder::UseLinearWrapSampler(UINT shaderRegister) {
	// 縦も横もWRAP(従来どおり)
	return UseLinearSampler(shaderRegister, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
}

RootSignatureBuilder& RootSignatureBuilder::UseLinearSampler(UINT shaderRegister,
	D3D12_TEXTURE_ADDRESS_MODE addressU, D3D12_TEXTURE_ADDRESS_MODE addressV) {
	useSampler_ = true;
	samplerRegister_ = shaderRegister;
	samplerAddressU_ = addressU;
	samplerAddressV_ = addressV;
	return *this;
}

ComPtr<ID3D12RootSignature> RootSignatureBuilder::Build(ID3D12Device* device) const {
	// ルートパラメーターと、テーブル用のDescriptorRangeを、足した数ぶん用意する
	// (rangesは、ここで大きさを決めてから使う。途中で大きさが変わると、アドレスがずれてしまうため)
	std::vector<D3D12_ROOT_PARAMETER> rootParams(params_.size());
	std::vector<D3D12_DESCRIPTOR_RANGE> ranges(params_.size());

	for (size_t i = 0; i < params_.size(); ++i) {
		const Param& p = params_[i];
		rootParams[i].ParameterType = p.type;
		rootParams[i].ShaderVisibility = p.visibility;

		if (p.type == D3D12_ROOT_PARAMETER_TYPE_CBV) {
			// CBV: 荷物(定数バッファ)のアドレスを直接受け取る
			rootParams[i].Descriptor.ShaderRegister = p.shaderRegister;
		}
		else {
			// テーブル: SRVヒープの「何番目か」を受け取る(テクスチャやStructuredBuffer)
			ranges[i].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;   // StructuredBufferもSRV
			ranges[i].NumDescriptors = 1;
			ranges[i].BaseShaderRegister = p.shaderRegister;
			ranges[i].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
			rootParams[i].DescriptorTable.NumDescriptorRanges = 1;
			rootParams[i].DescriptorTable.pDescriptorRanges = &ranges[i];
		}
	}

	D3D12_ROOT_SIGNATURE_DESC desc{};
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
	desc.pParameters = rootParams.data();
	desc.NumParameters = static_cast<UINT>(rootParams.size());

	// 静的サンプラー(受付表の中に、設定を直接書き込む。描くたびに渡さなくてよい)
	D3D12_STATIC_SAMPLER_DESC sampler{};
	if (useSampler_) {
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;   // バイリニアフィルタ
		sampler.AddressU = samplerAddressU_;   // 横の0~1の範囲外の扱い
		sampler.AddressV = samplerAddressV_;   // 縦の0~1の範囲外の扱い
		sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;   // 比較しない
		sampler.MaxLOD = D3D12_FLOAT32_MAX;   // ありったけのMipmapを使う
		sampler.ShaderRegister = samplerRegister_;
		sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;   // PixelShaderで使う
		desc.pStaticSamplers = &sampler;
		desc.NumStaticSamplers = 1;
	}

	//シリアライズしてバイナリにする
	Microsoft::WRL::ComPtr<ID3DBlob> sigBlob, errBlob;
	HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob);
	if (FAILED(hr)) {
		if (errBlob) {
			Logger::Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));
		}
		assert(false);
		return nullptr;
	}

	ComPtr<ID3D12RootSignature> rootSignature;
	hr = device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature));
	assert(SUCCEEDED(hr));
	return rootSignature;
}

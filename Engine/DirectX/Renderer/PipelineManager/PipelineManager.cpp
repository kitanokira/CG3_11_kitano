#include "PipelineManager.h"
#include "../DXCManager/DXCManager.h"
#include"../../../WIndow/WindowConfig.h"
#include"../../../Utility/StringUtil.h"
#include <cassert>

std::unique_ptr<PipelineManager> PipelineManager::sInstance_=nullptr;
PipelineManager* PipelineManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<PipelineManager>(new PipelineManager());
	}
	return sInstance_.get();
}

void PipelineManager::Terminate() {
	sInstance_.reset(); // ここで確実にComPtr達が解放される
}

void PipelineManager::Initialize(ID3D12Device* device, DXCManager* dxcManager) {
	//PSOの設定
	CreateObject3DPipeline(device, dxcManager);  //3dObeject対応
	CreateSpritePipeline(device, dxcManager);    //2dSprite対応
	CreatePrimitivePipeline(device, dxcManager); //Primitive(線)対応

	//ビューポート
	//クライアント領域サイズと一緒にして画面全体に表示
	viewport_.Width = kClientWidth;
	viewport_.Height = kClientHeight;
	viewport_.TopLeftX = 0;
	viewport_.TopLeftY = 0;
	viewport_.MinDepth = 0.0f;
	viewport_.MaxDepth = 1.0f;

	//シーザ矩形
	//基本的にビューポートと同じ形が構成されるようにする
	scissorRect_.left = 0;
	scissorRect_.right = kClientWidth;
	scissorRect_.top = 0;
	scissorRect_.bottom = kClientHeight;
}

//======================================================================================--
//  ブレンドモードからBlendStateを作る関数
//   新しいブレンドモードを足したいときは、enumとここのcaseを1つ足すだけ
D3D12_BLEND_DESC PipelineManager::MakeBlendDesc(BlendMode mode) {
	D3D12_BLEND_DESC desc{};
	auto& rt = desc.RenderTarget[0];

	//すべての色要素を書き込む
	rt.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	//αの設定は全モード共通
	rt.SrcBlendAlpha = D3D12_BLEND_ONE;
	rt.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	rt.DestBlendAlpha = D3D12_BLEND_ZERO;

	//ブレンドなし
	if (mode == kBlendModeNone) {
		rt.BlendEnable = FALSE;
		return desc;
	}
	rt.BlendEnable = TRUE;

	switch (mode) {
	case kBlendModeNormal:   // Src*SrcA + Dest*(1-SrcA)
		rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
		break;
	case kBlendModeAdd:      // Src*SrcA + Dest*1
		rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_ONE;
		break;
	case kBlendModeSubtract: // Dest*1 - Src*SrcA  (REV_SUBTRACT = Dest - Src)
		rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		rt.BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
		rt.DestBlend = D3D12_BLEND_ONE;
		break;
	case kBlendModeMultiply: // Src*0 + Dest*Src
		rt.SrcBlend = D3D12_BLEND_ZERO;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_SRC_COLOR;
		break;
	case kBlendModeScreen:   // Src*(1-Dest) + Dest*1
		rt.SrcBlend = D3D12_BLEND_INV_DEST_COLOR;
		rt.BlendOp = D3D12_BLEND_OP_ADD;
		rt.DestBlend = D3D12_BLEND_ONE;
		break;
	default:
		break;
	}
	return desc;
}

//======================================================================================--
void PipelineManager::CreateObject3DPipeline(ID3D12Device* device, DXCManager* dxcManager) {
	HRESULT hr;

	D3D12_ROOT_SIGNATURE_DESC desc{};//rootSignature
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};
	descriptorRange[0].BaseShaderRegister = 0;//0から始まる
	descriptorRange[0].NumDescriptors = 1;//数が１つ
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; //SRVを使用
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER params[6] = {};//RootParameter
	params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // Material
	params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShader
	params[0].Descriptor.ShaderRegister = 0;//レジスタ番号０とバインド

	params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // WorldTransform
	params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	params[1].Descriptor.ShaderRegister = 0; // b0 (VS)

	params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // Camera
	params[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	params[2].Descriptor.ShaderRegister = 1; // b1 (VS)

	params[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // Texture
	params[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL; // PixelShader
	params[3].DescriptorTable.pDescriptorRanges = descriptorRange;
	params[3].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);

	params[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // DirectionalLight
	params[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShaderで使う
	params[4].Descriptor.ShaderRegister = 1;//レジスタ番号1とバインド

	params[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	params[5].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	params[5].Descriptor.ShaderRegister = 2; // b2 (PS)

	desc.pParameters = params;
	desc.NumParameters = _countof(params);

	D3D12_STATIC_SAMPLER_DESC sampler[1] = {};
	sampler[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;//バイリニアフィルタ
	sampler[0].AddressU = sampler[0].AddressV = sampler[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;//0~1の範囲外をリピート
	sampler[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;//比較しない
	sampler[0].MaxLOD = D3D12_FLOAT32_MAX;//ありったけのMipmapを使う
	sampler[0].ShaderRegister = 0;//レジスタ番号0を使う
	sampler[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShaderで使う
	desc.pStaticSamplers = sampler;
	desc.NumStaticSamplers = _countof(sampler);

	//シリアライズしてバイナリする
	Microsoft::WRL::ComPtr<ID3DBlob> sigBlob, errBlob;
	hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob);
	if (FAILED(hr)) {

		if (errBlob) {
			Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));

		}

		assert(false);
		return;
	}
	hr = device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&object3DPipeline_.rootSignature));
	assert(SUCCEEDED(hr));

	//InputLayerの設定 
	D3D12_INPUT_ELEMENT_DESC inputElements[3] = {};
	inputElements[0].SemanticName = "POSITION";
	inputElements[0].SemanticIndex = 0;
	inputElements[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElements[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElements[1].SemanticName = "TEXCOORD";
	inputElements[1].SemanticIndex = 0;
	inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	inputElements[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElements[2].SemanticName = "NORMAL";
	inputElements[2].SemanticIndex = 0;
	inputElements[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElements[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	D3D12_INPUT_LAYOUT_DESC inputLayout{};
	inputLayout.pInputElementDescs = inputElements;
	inputLayout.NumElements = _countof(inputElements);


	D3D12_RASTERIZER_DESC raster{};//RasterizerStateの設定
	//裏面(時計周り)を表示しない
	raster.CullMode = D3D12_CULL_MODE_BACK;
	//三角形の中を塗りつぶす
	raster.FillMode = D3D12_FILL_MODE_SOLID;

	object3DPipeline_.vertexShaderBlob = dxcManager->CompileShader(L"Object3d.VS.hlsl", L"vs_6_0");
	object3DPipeline_.pixelShaderBlob = dxcManager->CompileShader(L"Object3d.PS.hlsl", L"ps_6_0");
	assert(object3DPipeline_.vertexShaderBlob && object3DPipeline_.pixelShaderBlob);


	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = object3DPipeline_.rootSignature.Get();//RootSignature
	psoDesc.InputLayout = inputLayout;// InputLayout
	psoDesc.VS = { object3DPipeline_.vertexShaderBlob->GetBufferPointer(), object3DPipeline_.vertexShaderBlob->GetBufferSize() };//VertexShader
	psoDesc.PS = { object3DPipeline_.pixelShaderBlob->GetBufferPointer(), object3DPipeline_.pixelShaderBlob->GetBufferSize() };// PixelShader

	psoDesc.RasterizerState = raster;//RasterizerState
	//書き込むRTVの情報
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	//利用するトポロジ(形状)のタイプ。三角形
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	//どのように画面に色を打ち込むかの設定(気にしなくていい)
	psoDesc.SampleDesc.Count = 1;
	psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	D3D12_DEPTH_STENCIL_DESC depth{};//DepthStencilStateの設定
	depth.DepthEnable = true;//Depyhの機能有効化
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;//Depyh値を書き込む
	depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;//小さいものを優先して表示する
	psoDesc.DepthStencilState = depth;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	// 母体をコピーして、BlendStateだけ差し替えてモードの数だけ作る
	for (int i = 0; i < kCountOfBlendMode; ++i) {
		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = psoDesc;           // 母体をコピー
		desc.BlendState = MakeBlendDesc(static_cast<BlendMode>(i));  // ブレンドだけ差し替え
		hr = device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&object3DPipeline_.pipelineStates[i]));
		assert(SUCCEEDED(hr));
	}

}

//======================================================================================--
//sprite用
void PipelineManager::CreateSpritePipeline(ID3D12Device* device, DXCManager* dxcManager) {
	HRESULT hr;

	D3D12_ROOT_SIGNATURE_DESC desc{};//rootSignature
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};
	descriptorRange[0].BaseShaderRegister = 0;//0から始まる
	descriptorRange[0].NumDescriptors = 1;//数が１つ
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; //SRVを使用
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER params[3] = {};//RootParameter
	params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // Material
	params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShader
	params[0].Descriptor.ShaderRegister = 0;//レジスタ番号０とバインド

	params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // WVP
	params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;//VertexShader
	params[1].Descriptor.ShaderRegister = 0;//レジスタ番号０とバインド

	params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // Texture
	params[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL; // PixelShader
	params[2].DescriptorTable.pDescriptorRanges = descriptorRange;
	params[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);

	desc.pParameters = params;
	desc.NumParameters = _countof(params);

	D3D12_STATIC_SAMPLER_DESC sampler[1] = {};
	sampler[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;//バイリニアフィルタ
	sampler[0].AddressU = sampler[0].AddressV = sampler[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;//0~1の範囲外をリピート
	sampler[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;//比較しない
	sampler[0].MaxLOD = D3D12_FLOAT32_MAX;//ありったけのMipmapを使う
	sampler[0].ShaderRegister = 0;//レジスタ番号0を使う
	sampler[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShaderで使う
	desc.pStaticSamplers = sampler;
	desc.NumStaticSamplers = _countof(sampler);

	//シリアライズしてバイナリする
	Microsoft::WRL::ComPtr<ID3DBlob> sigBlob, errBlob;
	hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob);
	if (FAILED(hr)) {

		if (errBlob) {
			Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));

		}

		assert(false);
		return;
	}
	hr = device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&spritePipeline_.rootSignature));
	assert(SUCCEEDED(hr));

	//InputLayerの設定 
	D3D12_INPUT_ELEMENT_DESC inputElements[3] = {};
	inputElements[0].SemanticName = "POSITION";
	inputElements[0].SemanticIndex = 0;
	inputElements[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElements[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElements[1].SemanticName = "TEXCOORD";
	inputElements[1].SemanticIndex = 0;
	inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	inputElements[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElements[2].SemanticName = "NORMAL";
	inputElements[2].SemanticIndex = 0;
	inputElements[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElements[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	D3D12_INPUT_LAYOUT_DESC inputLayout{};
	inputLayout.pInputElementDescs = inputElements;
	inputLayout.NumElements = _countof(inputElements);

	

	D3D12_RASTERIZER_DESC raster{};//RasterizerStateの設定
	//裏面(時計周り)を表示しない
	raster.CullMode = D3D12_CULL_MODE_BACK;
	//三角形の中を塗りつぶす
	raster.FillMode = D3D12_FILL_MODE_SOLID;

	spritePipeline_.vertexShaderBlob = dxcManager->CompileShader(L"Sprite.VS.hlsl", L"vs_6_0");
	spritePipeline_.pixelShaderBlob = dxcManager->CompileShader(L"Sprite.PS.hlsl", L"ps_6_0");
	assert(spritePipeline_.vertexShaderBlob && spritePipeline_.pixelShaderBlob);


	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = spritePipeline_.rootSignature.Get();//RootSignature
	psoDesc.InputLayout = inputLayout;// InputLayout
	psoDesc.VS = { spritePipeline_.vertexShaderBlob->GetBufferPointer(), spritePipeline_.vertexShaderBlob->GetBufferSize() };//VertexShader
	psoDesc.PS = { spritePipeline_.pixelShaderBlob->GetBufferPointer(), spritePipeline_.pixelShaderBlob->GetBufferSize() };// PixelShader
	
	psoDesc.RasterizerState = raster;//RasterizerState
	//書き込むRTVの情報
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	//利用するトポロジ(形状)のタイプ。三角形
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	//どのように画面に色を打ち込むかの設定(気にしなくていい)
	psoDesc.SampleDesc.Count = 1;
	psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	D3D12_DEPTH_STENCIL_DESC depth{};//DepthStencilStateの設定
	depth.DepthEnable = true;//Depyhの機能有効化
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;//Depyh値を書き込む
	depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;//小さいものを優先して表示する
	psoDesc.DepthStencilState = depth;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	// 母体をコピーして、BlendStateだけ差し替えてモードの数だけ作る
	for (int i = 0; i < kCountOfBlendMode; ++i) {
		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = psoDesc;           // 母体をコピー
		desc.BlendState = MakeBlendDesc(static_cast<BlendMode>(i));  // ブレンドだけ差し替え
		hr = device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&spritePipeline_.pipelineStates[i]));
		assert(SUCCEEDED(hr));
	}

}

//======================================================================================--
//primitive(線分など)用
void PipelineManager::CreatePrimitivePipeline(ID3D12Device * device, DXCManager * dxcManager) {
	HRESULT hr;

	D3D12_ROOT_SIGNATURE_DESC desc{};//rootSignature
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	// Object3D/Spriteと違い、テクスチャもサンプラーも使わないので
	// DescriptorRangeやStaticSamplerの設定は不要
	D3D12_ROOT_PARAMETER params[1] = {};//RootParameter
	params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // ViewProjection
	params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;//VertexShaderのみで使う
	params[0].Descriptor.ShaderRegister = 0;//レジスタ番号０とバインド(b0)

	desc.pParameters = params;
	desc.NumParameters = _countof(params);
	// desc.pStaticSamplers / NumStaticSamplers は設定しない(サンプラー未使用のため)

	//シリアライズしてバイナリする
	Microsoft::WRL::ComPtr<ID3DBlob> sigBlob, errBlob;
	hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob);
	if (FAILED(hr)) {

		if (errBlob) {
			Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));

		}

		assert(false);
		return;
	}
	hr = device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&primitivePipeline_.rootSignature));
	assert(SUCCEEDED(hr));

	//InputLayerの設定
	//POSITION(float3) + COLOR(float4) の2要素のみ。Object3Dと違いTEXCOORD/NORMALは不要
	D3D12_INPUT_ELEMENT_DESC inputElements[2] = {};
	inputElements[0].SemanticName = "POSITION";
	inputElements[0].SemanticIndex = 0;
	inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElements[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElements[1].SemanticName = "COLOR";
	inputElements[1].SemanticIndex = 0;
	inputElements[1].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElements[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	D3D12_INPUT_LAYOUT_DESC inputLayout{};
	inputLayout.pInputElementDescs = inputElements;
	inputLayout.NumElements = _countof(inputElements);

	//BlendStateの設定
	D3D12_BLEND_DESC blendDesc{};
	//すべての色要素を書き込む 半透明が有効になるように設定
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;

	D3D12_RASTERIZER_DESC raster{};//RasterizerStateの設定
	//線には裏表の概念がないためカリングしない
	raster.CullMode = D3D12_CULL_MODE_NONE;
	raster.FillMode = D3D12_FILL_MODE_SOLID;

	primitivePipeline_.vertexShaderBlob = dxcManager->CompileShader(L"PrimitiveVS.hlsl", L"vs_6_0");
	primitivePipeline_.pixelShaderBlob = dxcManager->CompileShader(L"PrimitivePS.hlsl", L"ps_6_0");
	assert(primitivePipeline_.vertexShaderBlob && primitivePipeline_.pixelShaderBlob);


	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = primitivePipeline_.rootSignature.Get();//RootSignature
	psoDesc.InputLayout = inputLayout;// InputLayout
	psoDesc.VS = { primitivePipeline_.vertexShaderBlob->GetBufferPointer(), primitivePipeline_.vertexShaderBlob->GetBufferSize() };//VertexShader
	psoDesc.PS = { primitivePipeline_.pixelShaderBlob->GetBufferPointer(), primitivePipeline_.pixelShaderBlob->GetBufferSize() };// PixelShader
	psoDesc.BlendState = blendDesc;//BlendState
	psoDesc.RasterizerState = raster;//RasterizerState
	//書き込むRTVの情報
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	//利用するトポロジ(形状)のタイプ 三角形ではなく線分
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
	psoDesc.SampleDesc.Count = 1;
	psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	D3D12_DEPTH_STENCIL_DESC depth{};//DepthStencilStateの設定
	depth.DepthEnable = true;//Depthテストは有効(奥のオブジェクトに隠れさせたい)
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;//★Depth値は書き込まない(線が他の描画のZを汚さないように)
	depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	psoDesc.DepthStencilState = depth;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	hr = device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&primitivePipeline_.pipelineState));
	assert(SUCCEEDED(hr));
}

void PipelineManager::Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind, BlendMode blendMode) {
	// 同じ種類が連続している場合は何もしない（軽量化、必須ではないが安全）
	if (!firstBind_ && boundKind_ == kind) return;

	const PipelineSet& p = 
		(kind == PipelineKind::Object3D) ? object3DPipeline_ :
		(kind == PipelineKind::Sprite) ? spritePipeline_ :
		primitivePipeline_;

	// ★変更: 「種類が変わったとき」だけ、RootSignatureなどを設定する
	//        (ブレンドモードだけ変わる場合はPSOの差し替えだけ行う)
	if (firstBind_ || boundKind_ != kind) {
		commandList->RSSetViewports(1, &viewport_);
		commandList->RSSetScissorRects(1, &scissorRect_);
		commandList->SetGraphicsRootSignature(p.rootSignature.Get());
		commandList->IASetPrimitiveTopology(
			kind == PipelineKind::Primitive
			? D3D_PRIMITIVE_TOPOLOGY_LINELIST
			: D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}

	// ★変更: pipelineState → pipelineStates[blendMode]
	commandList->SetPipelineState(p.pipelineStates[blendMode].Get());

	boundKind_ = kind;
	boundBlend_ = blendMode;
	firstBind_ = false;
}
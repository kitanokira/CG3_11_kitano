#include "PipelineManager.h"
#include "DirectXCommon.h"
#include"Base/Logger.h"
#include <cassert>

std::unique_ptr<PipelineManager> PipelineManager::sInstance_ = nullptr;
PipelineManager* PipelineManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<PipelineManager>(new PipelineManager());
	}
	return sInstance_.get();
}

void PipelineManager::Terminate() {
	sInstance_.reset(); // ここで確実にComPtr達が解放される
}

void PipelineManager::Initialize(ID3D12Device* device) {
	//PSOの設定
	CreateObject3DPipeline(device);  //3dObeject対応
	CreateSpritePipeline(device);    //2dSprite対応
	CreatePrimitivePipeline(device); //Primitive(線)対応
	CreateParticlePipeline(device);  //Particle(StructuredBufferのインスタンシング)対応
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
void PipelineManager::CreateObject3DPipeline(ID3D12Device* device) {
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
			Logger::Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));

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

	object3DPipeline_.vertexShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/Object3d.VS.hlsl", L"vs_6_0");
	object3DPipeline_.pixelShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/Object3d.PS.hlsl", L"ps_6_0");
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
		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescCopy = psoDesc;           // 母体をコピー
		psoDescCopy.BlendState = MakeBlendDesc(static_cast<BlendMode>(i));  // ブレンドだけ差し替え
		hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&object3DPipeline_.pipelineStates[i]));
		assert(SUCCEEDED(hr));

		// 深度を書き込まない版も作る(半透明用。深度テストは残るので、不透明な物には隠れる)
		psoDescCopy.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&object3DPipeline_.pipelineStatesNoDepthWrite[i]));
		assert(SUCCEEDED(hr));
	}

}

//======================================================================================--
//sprite用
void PipelineManager::CreateSpritePipeline(ID3D12Device* device) {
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
			Logger::Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));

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

	spritePipeline_.vertexShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/Sprite.VS.hlsl", L"vs_6_0");
	spritePipeline_.pixelShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/Sprite.PS.hlsl", L"ps_6_0");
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
	depth.DepthEnable = false;//2Dは深度を使わない(描いた順で重ねる)
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;//Depth値は書き込まない
	depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;//小さいものを優先して表示する
	psoDesc.DepthStencilState = depth;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	// 母体をコピーして、BlendStateだけ差し替えてモードの数だけ作る
	for (int i = 0; i < kCountOfBlendMode; ++i) {
		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescCopy = psoDesc;           // 母体をコピー
		psoDescCopy.BlendState = MakeBlendDesc(static_cast<BlendMode>(i));  // ブレンドだけ差し替え
		hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&spritePipeline_.pipelineStates[i]));
		assert(SUCCEEDED(hr));
	}

}

//======================================================================================--
void PipelineManager::CreateParticlePipeline(ID3D12Device* device) {
	HRESULT hr;

	D3D12_ROOT_SIGNATURE_DESC desc{};//rootSignature
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	// 粒の配列(StructuredBuffer)のSRV。VertexShaderのt0
	D3D12_DESCRIPTOR_RANGE instancingRange[1] = {};
	instancingRange[0].BaseShaderRegister = 0;//t0
	instancingRange[0].NumDescriptors = 1;
	instancingRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; //StructuredBufferもSRV
	instancingRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// テクスチャのSRV。PixelShaderのt0
	D3D12_DESCRIPTOR_RANGE textureRange[1] = {};
	textureRange[0].BaseShaderRegister = 0;//t0
	textureRange[0].NumDescriptors = 1;
	textureRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	textureRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER params[3] = {};//RootParameter
	params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // 粒の配列(VS, t0)
	params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	params[0].DescriptorTable.pDescriptorRanges = instancingRange;
	params[0].DescriptorTable.NumDescriptorRanges = _countof(instancingRange);

	params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // Camera(VS, b0)
	params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	params[1].Descriptor.ShaderRegister = 0;

	params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // Texture(PS, t0)
	params[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	params[2].DescriptorTable.pDescriptorRanges = textureRange;
	params[2].DescriptorTable.NumDescriptorRanges = _countof(textureRange);

	desc.pParameters = params;
	desc.NumParameters = _countof(params);

	D3D12_STATIC_SAMPLER_DESC sampler[1] = {};
	sampler[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;//バイリニアフィルタ
	sampler[0].AddressU = sampler[0].AddressV = sampler[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	sampler[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	sampler[0].MaxLOD = D3D12_FLOAT32_MAX;
	sampler[0].ShaderRegister = 0;
	sampler[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	desc.pStaticSamplers = sampler;
	desc.NumStaticSamplers = _countof(sampler);

	//シリアライズしてバイナリする
	Microsoft::WRL::ComPtr<ID3DBlob> sigBlob, errBlob;
	hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob);
	if (FAILED(hr)) {
		if (errBlob) {
			Logger::Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));
		}
		assert(false);
		return;
	}
	hr = device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&particlePipeline_.rootSignature));
	assert(SUCCEEDED(hr));

	//InputLayoutの設定(板ポリの頂点は VertexData。Object3Dと同じ)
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
	// 板ポリは、裏からも見えるようにする(カメラ目線にする前の段階なので、裏から見ることがある)
	raster.CullMode = D3D12_CULL_MODE_NONE;
	raster.FillMode = D3D12_FILL_MODE_SOLID;

	particlePipeline_.vertexShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/Particle.VS.hlsl", L"vs_6_0");
	particlePipeline_.pixelShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/Particle.PS.hlsl", L"ps_6_0");
	assert(particlePipeline_.vertexShaderBlob && particlePipeline_.pixelShaderBlob);

	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = particlePipeline_.rootSignature.Get();
	psoDesc.InputLayout = inputLayout;
	psoDesc.VS = { particlePipeline_.vertexShaderBlob->GetBufferPointer(), particlePipeline_.vertexShaderBlob->GetBufferSize() };
	psoDesc.PS = { particlePipeline_.pixelShaderBlob->GetBufferPointer(), particlePipeline_.pixelShaderBlob->GetBufferSize() };

	psoDesc.RasterizerState = raster;
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.SampleDesc.Count = 1;
	psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	D3D12_DEPTH_STENCIL_DESC depth{};//DepthStencilStateの設定
	depth.DepthEnable = true;                             // 深度テストはする(不透明なものの奥では、隠れる)
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;   // 深度は書き込まない(粒どうしが、お互いを消さないように)
	depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	psoDesc.DepthStencilState = depth;
	psoDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	// 母体をコピーして、BlendStateだけ差し替えてモードの数だけ作る
	for (int i = 0; i < kCountOfBlendMode; ++i) {
		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescCopy = psoDesc;
		psoDescCopy.BlendState = MakeBlendDesc(static_cast<BlendMode>(i));
		hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&particlePipeline_.pipelineStates[i]));
		assert(SUCCEEDED(hr));
	}
}

//======================================================================================--
//primitive(線分など)用
void PipelineManager::CreatePrimitivePipeline(ID3D12Device* device) {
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
			Logger::Log(reinterpret_cast<char*>(errBlob->GetBufferPointer()));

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


	D3D12_RASTERIZER_DESC raster{};//RasterizerStateの設定
	//線には裏表の概念がないためカリングしない
	raster.CullMode = D3D12_CULL_MODE_NONE;
	raster.FillMode = D3D12_FILL_MODE_SOLID;

	primitivePipeline_.vertexShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/PrimitiveVS.hlsl", L"vs_6_0");
	primitivePipeline_.pixelShaderBlob = DirectXCommon::GetInstance()->CompileShader(L"Engine/Shaders/PrimitivePS.hlsl", L"ps_6_0");
	assert(primitivePipeline_.vertexShaderBlob && primitivePipeline_.pixelShaderBlob);


	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
	psoDesc.pRootSignature = primitivePipeline_.rootSignature.Get();//RootSignature
	psoDesc.InputLayout = inputLayout;// InputLayout
	psoDesc.VS = { primitivePipeline_.vertexShaderBlob->GetBufferPointer(), primitivePipeline_.vertexShaderBlob->GetBufferSize() };//VertexShader
	psoDesc.PS = { primitivePipeline_.pixelShaderBlob->GetBufferPointer(), primitivePipeline_.pixelShaderBlob->GetBufferSize() };// PixelShader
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

	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescCopy = psoDesc;
	psoDescCopy.BlendState = MakeBlendDesc(kBlendModeNone);
	hr = device->CreateGraphicsPipelineState(&psoDescCopy, IID_PPV_ARGS(&primitivePipeline_.pipelineStates[kBlendModeNone]));
	assert(SUCCEEDED(hr));
}

void PipelineManager::Bind(ID3D12GraphicsCommandList* commandList, PipelineKind kind) {

	// Primitive(線)はNoneのPSOしか作っていないので、常にNone固定にする
	const BlendMode blendMode = (kind == PipelineKind::Primitive)
		? kBlendModeNone
		: currentBlend_[static_cast<size_t>(kind)];

	// 深度書き込みの設定が効くのはObject3Dだけ(Sprite/Primitiveは、元から専用の設定を持っている)
	const bool depthWrite = (kind == PipelineKind::Object3D) ? depthWrite3D_ : true;

	// 同じ種類が連続している場合は何もしない（軽量化、必須ではないが安全）
	if (!firstBind_ && boundKind_ == kind && boundBlend_ == blendMode && boundDepthWrite_ == depthWrite) return;

	const PipelineSet& p =
		(kind == PipelineKind::Object3D) ? object3DPipeline_ :
		(kind == PipelineKind::Sprite) ? spritePipeline_ :
		(kind == PipelineKind::Particle) ? particlePipeline_ :
		primitivePipeline_;

	//種類が変わったとき」だけ、RootSignatureなどを設定する
	//        (ブレンドモードだけ変わる場合はPSOの差し替えだけ行う)
	if (firstBind_ || boundKind_ != kind) {
		commandList->SetGraphicsRootSignature(p.rootSignature.Get());
		commandList->IASetPrimitiveTopology(
			kind == PipelineKind::Primitive
			? D3D_PRIMITIVE_TOPOLOGY_LINELIST
			: D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}

	//pipelineState → pipelineStates[blendMode](深度を書かない設定のときは、専用の棚から選ぶ)
	const auto& pipelineState = depthWrite ? p.pipelineStates[blendMode] : p.pipelineStatesNoDepthWrite[blendMode];
	commandList->SetPipelineState(pipelineState.Get());

	boundKind_ = kind;
	boundBlend_ = blendMode;
	boundDepthWrite_ = depthWrite;
	firstBind_ = false;
}
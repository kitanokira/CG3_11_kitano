#include"Triangle.h"
#include "../DXCManager/DXCManager.h"
#include <cassert>

#include"../../Utility/StringUtil.h"
#include"../../Window/WindowConfig.h"

Triangle::Triangle(ID3D12Device* device,
	DXCManager* dxcManager) {
	/*==========
	VertexResource生成
	============*/
	PipelineState(device, dxcManager);

	/*==================
	MaterialResourceの設定
	==================*/
	MaterialResource(device);

	/*==================
	WvpResourceの設定
	==================*/
	WvpResource(device);

	/*==================
	DirectionalLightResourceの設定
	==================*/
	DirectionalLightResource(device);

	/*========
	PSOの設定
	==========*/
	VertexResource(device);

	// ビューポート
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

Triangle::~Triangle() {
	finalize();
}

void Triangle::finalize() {
	for (int i = 0; i < kMaxDrawCount; i++) {
		if (wvpResources_[i])      wvpResources_[i]->Release();
		if (materialResources_[i]) materialResources_[i]->Release();
	}
	if (directionalLightResource_)directionalLightResource_->Release();
	if (vertexResource_) vertexResource_->Release();
	if (graphicsPipelineState_) graphicsPipelineState_->Release();
	if (rootSignature_) rootSignature_->Release();
	if (pixelShaderBlob_) pixelShaderBlob_->Release();
	if (vertexShaderBlob_) vertexShaderBlob_->Release();
}

void Triangle::Update(const Transform& transform, const  Transform& cameraTransform, const Transform& uvTransform, int index) {
	Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
	Matrix4x4 cameraMatrix = MakeAffineMatrix(cameraTransform.scale, cameraTransform.rotate, cameraTransform.translate);
	Matrix4x4 viewMatrix = Inverse(cameraMatrix);
	Matrix4x4 projectionMatrix = MakePerspectiveFovMatrix(0.45f, float(kClientWidth) / float(kClientHeight), 0.1f, 100.0f);

	//GPU上のバッファ（にMapされたメモリ）を直接書き換える
	wvpDatas_[index]->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));

	wvpDatas_[index]->World = worldMatrix;

	// UV変換行列の更新
	materialDatas_[index]->uvTransform = MakeAffineMatrix(
		uvTransform.scale,
		uvTransform.rotate,
		uvTransform.translate
	);
}

//PipelineStateの設定
void Triangle::PipelineState(
	ID3D12Device* device,
	DXCManager* dxcManager) {
	HRESULT hr;

#pragma region RootSignature作成
	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};
	descriptionRootSignature.Flags =
		D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	//DEscriptorRangeの設定
	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};
	descriptorRange[0].BaseShaderRegister = 0; //0から始まる
	descriptorRange[0].NumDescriptors = 1; //数が１つ
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; //SRVを使う
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;//Offsetを自動計算


	//RootParameter作成。複数設定できるので配列。
	D3D12_ROOT_PARAMETER rootParameters[4] = {};
	// [0] Material用CBV (PixelShader)
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;  //CBVを使う
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL; //PixelShaderで使う
	rootParameters[0].Descriptor.ShaderRegister = 0; //レジスタ番号０とバインド

	// [1] WVP用CBV (VertexShader)
	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; //CBVを使う
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX; //VertexShaderで使う
	rootParameters[1].Descriptor.ShaderRegister = 0; //レジスタ番号０とバインド

	// [2] Texture用DescriptorTable (PixelShader)
	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;//DescriptorTableを使う
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShaderで使う
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;//Tableの中身の配列を指定
	rootParameters[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);//Tableで利用する数

	//Bind情報を追加する
	rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;      // CBVを使う
	rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;   // PixelShaderで使う
	rootParameters[3].Descriptor.ShaderRegister = 1;                      // レジスタ番号1

	descriptionRootSignature.pParameters = rootParameters; //ルートパラメータ配列へのポインタ
	descriptionRootSignature.NumParameters = _countof(rootParameters); //配列の長さ

	//シリアライズしてバイナリする
	ID3DBlob* signatureBlob = nullptr;
	ID3DBlob* errorBlob = nullptr;

	//StaticSamplerの設定
	D3D12_STATIC_SAMPLER_DESC staticSamplers[1] = {};
	staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;//バイリニアフィルタ
	staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;  //0~1の範囲外をリピート
	staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;//比較しない
	staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;//ありったけのMipmapを使う
	staticSamplers[0].ShaderRegister = 0; //レジスタ番号0を使う
	staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;//PixelShaderで使う
	descriptionRootSignature.pStaticSamplers = staticSamplers;
	descriptionRootSignature.NumStaticSamplers = _countof(staticSamplers);

	//GPU用バイナリに変換
	hr = D3D12SerializeRootSignature(
		&descriptionRootSignature,
		D3D_ROOT_SIGNATURE_VERSION_1,
		&signatureBlob,
		&errorBlob
	);

	if (FAILED(hr)) {

		if (errorBlob) {
			Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));

			errorBlob->Release();
			errorBlob = nullptr;
		}

		assert(false);
		return;
	}

	//バイナリを元に生成
	hr = device->CreateRootSignature(
		0,
		signatureBlob->GetBufferPointer(),
		signatureBlob->GetBufferSize(),
		IID_PPV_ARGS(&rootSignature_)
	);

	assert(SUCCEEDED(hr));

	signatureBlob->Release();
	signatureBlob = nullptr;
	// 成功失敗関係なく解放
	if (errorBlob) {
		errorBlob->Release();
		errorBlob = nullptr;
	}

#pragma endregion

#pragma region	InputLayerの設定 
	D3D12_INPUT_ELEMENT_DESC inputElementDescs[3] = {};
	inputElementDescs[0].SemanticName = "POSITION";
	inputElementDescs[0].SemanticIndex = 0;
	inputElementDescs[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElementDescs[0].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElementDescs[1].SemanticName = "TEXCOORD";
	inputElementDescs[1].SemanticIndex = 0;
	inputElementDescs[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	inputElementDescs[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	inputElementDescs[2].SemanticName = "NORMAL";
	inputElementDescs[2].SemanticIndex = 0;
	inputElementDescs[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElementDescs[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc{};
	inputLayoutDesc.pInputElementDescs = inputElementDescs;
	inputLayoutDesc.NumElements = _countof(inputElementDescs);
#pragma endregion

#pragma region BlendStateの設定
	D3D12_BLEND_DESC blendDesc{};
	//すべての色要素を書き込む
	blendDesc.RenderTarget[0].RenderTargetWriteMask =
		D3D12_COLOR_WRITE_ENABLE_ALL;

#pragma endregion

#pragma region RasterizerStateの設定
	D3D12_RASTERIZER_DESC rasterizerDesc{};
	//裏面(時計周り)を表示しない
	rasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;
	//三角形の中を塗りつぶす
	rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;

#pragma endregion

#pragma region Shaderをコンパイルする

	vertexShaderBlob_ = dxcManager->CompileShader(
		L"Object3d.VS.hlsl",
		L"vs_6_0"
	);

	pixelShaderBlob_ = dxcManager->CompileShader(
		L"Object3d.PS.hlsl",
		L"ps_6_0"
	);

	assert(vertexShaderBlob_ != nullptr);
	assert(pixelShaderBlob_ != nullptr);

#pragma endregion

#pragma region PSOを生成する
	D3D12_GRAPHICS_PIPELINE_STATE_DESC graphicsPipelineStateDesc{};
	graphicsPipelineStateDesc.pRootSignature = rootSignature_;//RootSignature
	graphicsPipelineStateDesc.InputLayout = inputLayoutDesc;// InputLayout
	graphicsPipelineStateDesc.VS = { vertexShaderBlob_->GetBufferPointer(),
	vertexShaderBlob_->GetBufferSize() };//VertexShader
	graphicsPipelineStateDesc.PS = { pixelShaderBlob_->GetBufferPointer(),
	pixelShaderBlob_->GetBufferSize() };// PixelShader
	graphicsPipelineStateDesc.BlendState = blendDesc;//BlendState
	graphicsPipelineStateDesc.RasterizerState = rasterizerDesc;//RasterizerState

	//書き込むRTVの情報
	graphicsPipelineStateDesc.NumRenderTargets = 1;
	graphicsPipelineStateDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	//利用するトポロジ(形状)のタイプ。三角形
	graphicsPipelineStateDesc.PrimitiveTopologyType =
		D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	//どのように画面に色を打ち込むかの設定(気にしなくていい)
	graphicsPipelineStateDesc.SampleDesc.Count = 1;
	graphicsPipelineStateDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

	//DepthStencilStateの設定
	//===============================================================================
	D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
	depthStencilDesc.DepthEnable = true;//Depyhの機能有効化
	depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;//Depyh値を書き込む
	depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;//小さいものを優先して表示する
	//depyhStencilの設定をPSOに
	graphicsPipelineStateDesc.DepthStencilState = depthStencilDesc;
	graphicsPipelineStateDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

	//===============================================================================
	//実際に生成
	hr = device->CreateGraphicsPipelineState(&graphicsPipelineStateDesc,
		IID_PPV_ARGS(&graphicsPipelineState_));
	assert(SUCCEEDED(hr));


#pragma endregion

}

//VertexResourceの設定
void Triangle::VertexResource(
	ID3D12Device* device) {

#pragma region VertexResourceを生成する
	vertexResource_ = CreateBufferResource(device, sizeof(VertexData) * 6);

#pragma endregion

#pragma region vertexBufferView_を作成する
	//頂点バッファビューを作成する

	//リソースの先頭のアドレスから使う
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	//使用するリソースのサイズは頂点3つ分のサイズ
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	//１頂点あたりのサイズ
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

#pragma endregion

#pragma region Resourceにデータを書き込む
	VertexData* vertexData = nullptr;
	//書き込むためのアドレスを取得
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	//左下
	vertexData[0].position = { -0.5f,-0.5f,0.0f,1.0f };
	vertexData[0].texcoord = { 0.0f, 1.0f };
	vertexData[0].normal = { 0.0f, 0.0f, -1.0f };
	//上
	vertexData[1].position = { 0.0f,0.5f,0.0f,1.0f };
	vertexData[1].texcoord = { 0.5f, 0.0f };
	vertexData[1].normal = { 0.0f, 0.0f, -1.0f };
	//右下
	vertexData[2].position = { 0.5f,-0.5f,0.0f,1.0f };
	vertexData[2].texcoord = { 1.0f, 1.0f };
	vertexData[2].normal = { 0.0f, 0.0f, -1.0f };


	// 左下2
	vertexData[3].position = { -0.5f,-0.5f, 0.5f, 1.0f };
	vertexData[3].texcoord = { 0.0f, 1.0f };
	vertexData[3].normal = { 0.0f, 0.0f, -1.0f };
	// 上2
	vertexData[4].position = { 0.0f, 0.0f, 0.0f, 1.0f };
	vertexData[4].texcoord = { 0.5f, 0.0f };
	vertexData[4].normal = { 0.0f, 0.0f, -1.0f };
	// 右下2
	vertexData[5].position = { 0.5f,-0.5f,-0.5f, 1.0f };
	vertexData[5].texcoord = { 1.0f, 1.0f };
	vertexData[5].normal = { 0.0f, 0.0f, -1.0f };

#pragma endregion
}

//MaterialResourceの設定
void Triangle::MaterialResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		//マテリアル用のリソースを設定する。今回はcolor１つ分のサイズを用意する
		materialResources_[i] = CreateBufferResource(device, sizeof(Material));

		//マテリアルのデータを書き込む
		//書き込むためのアドレスを取得
		materialResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&materialDatas_[i]));
		//色を書き込む
		materialDatas_[i]->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f); // 初期値は白
		materialDatas_[i]->enableLighting = true;
		materialDatas_[i]->padding[0] = 0.0f;
		materialDatas_[i]->padding[1] = 0.0f;
		materialDatas_[i]->padding[2] = 0.0f;
		materialDatas_[i]->uvTransform = MakeIdentity4x4();
	}
}

//WvpResourceの設定
void Triangle::WvpResource(ID3D12Device* device) {
	for (int i = 0; i < kMaxDrawCount; i++) {
		//Wvp用のリソースを設定する。Matrix4x4１つ分のサイズを用意する
		wvpResources_[i] = CreateBufferResource(device, sizeof(TransformationMatrix));
		//書き込むためのアドレスを取得
		wvpResources_[i]->Map(0, nullptr, reinterpret_cast<void**>(&wvpDatas_[i]));
		//単位行列を書き込む
		wvpDatas_[i]->WVP = MakeIdentity4x4();
	}
}

//DirectionalLightResourcの設定
void Triangle::DirectionalLightResource(ID3D12Device* device) {
	directionalLightResource_ = CreateBufferResource(device, sizeof(DirectionalLight));
	directionalLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&directionalLightData_));

	//デフォルト値
	directionalLightData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	directionalLightData_->direction = { 0.0f, -1.0f, 0.0f };
	directionalLightData_->intensity = 1.0f;
}

//BufferResourceを生成する関数
ID3D12Resource* Triangle::CreateBufferResource(
	ID3D12Device* device, size_t sizeInBytes) {
	HRESULT hr;
	D3D12_HEAP_PROPERTIES uploadHeapProperties{};
	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;//UploadHeapを使う
	//頂点リソースの設定
	D3D12_RESOURCE_DESC vertexResourceDesc{};
	//バッファリソース。テクスチャの場合はまた別の設定をする
	vertexResourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	vertexResourceDesc.Width = sizeInBytes;// リソースのサイズ。今回はVector4を３頂点分
	//バッファの場合はこれからは１にする決まり
	vertexResourceDesc.Height = 1;
	vertexResourceDesc.DepthOrArraySize = 1;
	vertexResourceDesc.MipLevels = 1;
	vertexResourceDesc.SampleDesc.Count = 1;
	//バッファの場合はこれにする決まり
	vertexResourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	//実際に頂点リソースを作る
	ID3D12Resource* resource = nullptr;
	hr = device->CreateCommittedResource(&uploadHeapProperties, D3D12_HEAP_FLAG_NONE,
		&vertexResourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));

	return resource;
}

void Triangle::SetTexture(D3D12_GPU_DESCRIPTOR_HANDLE srvHandle) {
	textureSrvHandleGPU_ = srvHandle;
}


void Triangle::Draw(
	ID3D12GraphicsCommandList* commandList, const Vector4& color, int index) {

	// 毎フレーム色を上書き（GPUに即反映）
	materialDatas_[index]->color = color;

#pragma region コマンドを積む
	/*========================================================================
	  1. 3D三角形の描画処理
	========================================================================*/

	// 3D用のVBVを設定（3D三角形用のデータ）
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);//VBVを設定
	//wvp用のCbufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, wvpResources_[index]->GetGPUVirtualAddress());
	//マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResources_[index]->GetGPUVirtualAddress());

	//SRVのDescriptorTableの先頭を設定。2はrootOarameter[2]である。
	commandList->SetGraphicsRootDescriptorTable(2, textureSrvHandleGPU_);
	//描画!(DrawCall/ドローコール)。３頂点で１つのインスタンス。インスタンスについては今後
	commandList->DrawInstanced(6, 1, 0, 0);

#pragma endregion
}

void Triangle::SetPipelineState(
	ID3D12GraphicsCommandList* commandList) {
	commandList->RSSetViewports(1, &viewport_);//Viewportを設定
	commandList->RSSetScissorRects(1, &scissorRect_);//Scissorの設定

	//RootSignatureを設定。PSOで設定しているけど別途設定が必要
	commandList->SetGraphicsRootSignature(rootSignature_);
	commandList->SetPipelineState(graphicsPipelineState_); //PSOを設定

	//形状を設定。PSOに設定してあるものとはまた別。同じ物を設定すると考えておけばよい
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);



	commandList->SetGraphicsRootConstantBufferView(
		3, directionalLightResource_->GetGPUVirtualAddress());
}
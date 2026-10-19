#include "ParticleSystem.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Graphics/TextureManager.h"
#include "Camera/Camera.h"
#include "Math/Random.h"
#include "Collision/Collision.h"
#include <algorithm>  
#include <numbers>

ParticleSystem::Particle ParticleSystem::MakeNewParticle(const Vector3& translate) {

	Particle particle;
	particle.transform.scale = { 1.0f, 1.0f, 1.0f };
	particle.transform.rotate = { 0.0f, 0.0f, Random::Range(-std::numbers::pi_v<float>, std::numbers::pi_v<float>) };
	// 発生場所 = 基準位置(Emitterの位置) + ランダムなずれ
	particle.transform.translate = translate + Random::RangeVector3({ -1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f });

	particle.velocity = Random::RangeVector3({ -1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f });
	particle.color = { Random::Range(0.0f, 1.0f), Random::Range(0.0f, 1.0f), Random::Range(0.0f, 1.0f), 1.0f };
	particle.lifeTime = Random::Range(10.0f, 11.0f);
	particle.currentTime = 0.0f;
	return particle;
}

void ParticleSystem::Initialize() {
	auto* dx = DirectXCommon::GetInstance();

	// ───  板ポリの頂点バッファ(1x1の四角形を、三角形2枚=6頂点で作る) ───
	vertexResource_ = dx->CreateBufferResource(sizeof(VertexData) * 6);

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));

	// 中心が原点、一辺が1。Yが上方向(3D座標系)。カメラ側(-Z)を向いた板
	// 三角形1枚目: 左上 → 右上 → 左下
	vertexData[0] = { { -0.5f,  0.5f, 0.0f, 1.0f },{ 0.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[1] = { { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[2] = { { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	// 三角形2枚目: 左下 → 右上 → 右下
	vertexData[3] = { { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[4] = { { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[5] = { { 0.5f, -0.5f, 0.0f, 1.0f },{ 1.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };

	vertexResource_->Unmap(0, nullptr);

	// ───  粒の配列バッファ(最大kMaxInstance個ぶん。Mapしたままにして、毎フレーム書き換える) ───
	instancingResource_ = dx->CreateBufferResource(sizeof(ParticleForGPU) * kMaxInstance);
	instancingResource_->Map(0, nullptr, reinterpret_cast<void**>(&instancingData_));

	// 念のため、全部を「単位行列・白」で初期化しておく(書き込んでいない部分が、ゴミにならないように)
	for (uint32_t i = 0; i < kMaxInstance; ++i) {
		instancingData_[i].world = MakeIdentity4x4();
		instancingData_[i].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	// ─── StructuredBufferのSRVを作る(Textureとは、設定が違う) ───
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;                                      // 構造体の並びは自由なので「不明」
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;                        // TextureではなくBufferとして使う
	srvDesc.Buffer.FirstElement = 0;                                           // 先頭から
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	srvDesc.Buffer.NumElements = kMaxInstance;                                 // 要素の数
	srvDesc.Buffer.StructureByteStride = sizeof(ParticleForGPU);               // 1要素の大きさ

	// SRVを置く場所の番号は、DirectXCommonから空き番号をもらう
	const uint32_t srvIndex = dx->AllocateSrvIndex();

	dx->GetDevice()->CreateShaderResourceView(
		instancingResource_.Get(), &srvDesc, dx->GetSRVCPUDescriptorHandle(srvIndex));
	instancingSrvHandleGPU_ = dx->GetSRVGPUDescriptorHandle(srvIndex);


}


void ParticleSystem::Update(float deltaTime, const Camera& camera) {

	// ─── 発生: 時間が溜まったら、粒を発生させる ───
	emitter_.frequencyTime += deltaTime;
	if (emitter_.frequency <= emitter_.frequencyTime) {
		EmitNow();
		emitter_.frequencyTime -= emitter_.frequency;   // 余計に過ぎた時間も、次の周期に持ち越す
	}

	numInstance_ = 0;   // 生きている粒を数え直す

	// ─── ビルボード行列(カメラの向きだけを取り出す。全員で共通なので、ループの前に1回だけ作る) ───
	Matrix4x4 billboardMatrix = MakeIdentity4x4();
	if (useBillboard_) {
		billboardMatrix = Inverse(camera.GetViewMatrix());   // ビュー行列の逆 = カメラのワールド行列
		// 平行移動(4行目)を消す。向きだけを使いたい(位置は、粒自身のtranslateで決める)
		billboardMatrix.m[3][0] = 0.0f;
		billboardMatrix.m[3][1] = 0.0f;
		billboardMatrix.m[3][2] = 0.0f;
	}

	// ─── 粒を更新する(消しながら回すので、forの ++ は書かず、最後で自分で進める) ───
	for (std::list<Particle>::iterator particleIterator = particles_.begin();
		particleIterator != particles_.end();) {

		Particle& particle = *particleIterator;

		// 寿命を過ぎた粒は、動かさず、描かない
		if (particle.lifeTime <= particle.currentTime) {
			particleIterator = particles_.erase(particleIterator);
			continue;
		}

		// Fieldの範囲内にいる粒には、加速度を与える(位置を動かす前に、速度を更新する)
		if (useField_ && Collision::IsCollision(accelerationField_.area, particle.transform.translate)) {
			particle.velocity += accelerationField_.acceleration * deltaTime;
		}

		// 動かす(速度の単位はm/s なので、経過時間を掛ける)
		particle.transform.translate += particle.velocity * deltaTime;
		particle.currentTime += deltaTime;

		if (numInstance_ < kMaxInstance) {
			// 寿命に近づくほどαを0へ(今フレームで寿命を超えた分は、負にならないように丸める)
			const float alpha = std::clamp(1.0f - (particle.currentTime / particle.lifeTime), 0.0f, 1.0f);

			// 生きている粒だけを、先頭から詰めてGPU用バッファに書く
			// world行列を作る
			Matrix4x4 worldMatrix;
			if (useBillboard_) {
				// スケール → 画面内の回転(Z軸) → カメラの向き → 平行移動 の順
				const Matrix4x4 scaleMatrix = MakeScaleMatrix(particle.transform.scale);
				const Matrix4x4 rotateZMatrix = MakeRotateZMatrix(particle.transform.rotate.z);
				const Matrix4x4 translateMatrix = MakeTranslateMatrix(particle.transform.translate);
				worldMatrix = Multiply(Multiply(Multiply(scaleMatrix, rotateZMatrix), billboardMatrix), translateMatrix);
			}
			else {
				worldMatrix = MakeAffineMatrix(
					particle.transform.scale, particle.transform.rotate, particle.transform.translate);
			}
			instancingData_[numInstance_].world = worldMatrix;

			instancingData_[numInstance_].color = particle.color;
			instancingData_[numInstance_].color.w = alpha;
			++numInstance_;
		}

		++particleIterator;   // 次の粒へ
	}
}

void ParticleSystem::Draw(const Camera& camera, int textureHandle) {
	if (numInstance_ == 0) {
		return;   // 生きている粒がなければ、何も描かない
	}

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// Particle用のRootSignature / PSOに切り替える
	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Particle);

	// 使うテクスチャ(-1なら白1x1)
	const D3D12_GPU_DESCRIPTOR_HANDLE texture = (textureHandle >= 0)
		? TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(textureHandle))
		: TextureManager::GetInstance()->GetWhiteTextureSRVHandle();

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootDescriptorTable(0, instancingSrvHandleGPU_);               // 粒の配列 (VS, t0)
	commandList->SetGraphicsRootConstantBufferView(1, camera.GetGPUVirtualAddress());      // カメラ (VS, b0)
	commandList->SetGraphicsRootDescriptorTable(2, texture);                               // テクスチャ (PS, t0)

	// 6頂点の板ポリを、生きている粒の数だけ、1回で描く
	commandList->DrawInstanced(6, numInstance_, 0, 0);
}

std::list<ParticleSystem::Particle> ParticleSystem::Emit(const Emitter& emitter) {
	std::list<Particle> particles;
	for (uint32_t i = 0; i < emitter.count; ++i) {
		particles.push_back(MakeNewParticle(emitter.transform.translate));
	}
	return particles;
}

void ParticleSystem::EmitNow() {
	// splice: 作ったlistを、particles_の末尾にそのままつなげる(コピーしない)
	particles_.splice(particles_.end(), Emit(emitter_));
}
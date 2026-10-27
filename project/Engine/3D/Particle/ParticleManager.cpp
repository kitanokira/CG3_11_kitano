#include"ParticleManager.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Graphics/SrvManager.h"
#include "Graphics/TextureManager.h"
#include "Camera/Camera.h"
#include "Camera/CameraManager.h"
#include "Math/Random.h"
#include "Collision/Collision.h"
#include <algorithm>
#include <cassert>
#include <numbers>

std::unique_ptr<ParticleManager> ParticleManager::sInstance_ = nullptr;

ParticleManager* ParticleManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<ParticleManager>(new ParticleManager());
	}
	return sInstance_.get();
}

void ParticleManager::Terminate() {
	sInstance_.reset();
}

ParticleManager::Particle ParticleManager::MakeNewParticle(const Vector3& translate, const EmitParams& params) {

	Particle particle;
	//大きさ: scaleMin ~ scaleMax のランダムな値。縦・横・奥行きは、同じ値にそろえる
	const float scale = Random::Range(params.scaleMin, params.scaleMax);
	particle.startScale = scale;
	particle.transform.scale = { scale, scale, scale };

	particle.transform.rotate = { 0.0f, 0.0f, Random::Range(-std::numbers::pi_v<float>, std::numbers::pi_v<float>) };
	particle.transform.translate = translate + Random::RangeVector3(params.offsetMin, params.offsetMax);

	particle.velocity = Random::RangeVector3(params.velocityMin, params.velocityMax);
	particle.acceleration = params.acceleration;
	particle.endScaleRatio = params.endScaleRatio;

	//色: ランダム指定ならこれまでどおり。そうでなければ、渡された色を使う
	if (params.randomColor) {
		particle.color = { Random::Range(0.0f, 1.0f), Random::Range(0.0f, 1.0f), Random::Range(0.0f, 1.0f), 1.0f };
	}
	else {
		particle.color = params.color;
	}

	particle.lifeTime = Random::Range(params.lifeMin, params.lifeMax);
	particle.currentTime = 0.0f;
	return particle;
}

void ParticleManager::RemoveParticleGroup(const std::string& name) {
	// 消す前に、GPUが使い終わっていること(PostDrawが毎フレームGPUを待つので、Updateの頭では安全)
	particleGroups_.erase(name);
}


void ParticleManager::Initialize() {
	auto* dx = DirectXCommon::GetInstance();

	// 板ポリの頂点バッファ
	vertexResource_ = dx->CreateBufferResource(sizeof(VertexData) * 6);
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(VertexData) * 6;
	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	VertexData* vertexData = nullptr;
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData));
	vertexData[0] = { { -0.5f,  0.5f, 0.0f, 1.0f },{ 0.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[1] = { { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[2] = { { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[3] = { { -0.5f, -0.5f, 0.0f, 1.0f },{ 0.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[4] = { { 0.5f,  0.5f, 0.0f, 1.0f },{ 1.0f, 0.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexData[5] = { { 0.5f, -0.5f, 0.0f, 1.0f },{ 1.0f, 1.0f },{ 0.0f, 0.0f, -1.0f } };
	vertexResource_->Unmap(0, nullptr);
}

void ParticleManager::CreateParticleGroup(const std::string& name, const std::string& textureFilePath) {
	// 同じ名前は、2回作れない(Debugでは止まって知らせる。Releaseでは、2回目を無視する)
	assert(particleGroups_.find(name) == particleGroups_.end() && "同じ名前のパーティクルグループが、2回作られた");
	if (particleGroups_.find(name) != particleGroups_.end()) {
		return;
	}

	// 新しい空のグループを、コンテナに登録する
	ParticleGroup& group = particleGroups_[name];

	// テクスチャを読み込む(同じパスなら、TextureManagerが、読み込み済みのものを返す)
	group.textureFilePath = textureFilePath;
	group.textureHandle = static_cast<int>(TextureManager::GetInstance()->Load(textureFilePath));

	// グループ専用の、粒の配列バッファ
	group.instancingResource = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ParticleForGPU) * kMaxInstance);
	group.instancingResource->Map(0, nullptr, reinterpret_cast<void**>(&group.instancingData));
	for (uint32_t i = 0; i < kMaxInstance; ++i) {
		group.instancingData[i].world = MakeIdentity4x4();
		group.instancingData[i].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	// SRVは、SrvManagerから空き番号をもらう(グループごとに、1個ずつ使う)
	auto* srvManager = SrvManager::GetInstance();
	const uint32_t srvIndex = srvManager->Allocate();
	srvManager->CreateSRVforStructuredBuffer(
		srvIndex, group.instancingResource.Get(), kMaxInstance, sizeof(ParticleForGPU));
	group.instancingSrvHandleGPU = srvManager->GetGPUDescriptorHandle(srvIndex);

}

void ParticleManager::Emit(const std::string& name, const Vector3& position, uint32_t count) {
	// 性質を指定しない時は、初期値(これまでと同じ動き)で発生させる
	Emit(name, position, count, EmitParams{});
}

void ParticleManager::Emit(const std::string& name, const Vector3& position, uint32_t count, const EmitParams& params) {
	const auto it = particleGroups_.find(name);
	assert(it != particleGroups_.end() && "未登録のパーティクルグループ名。先にCreateParticleGroupを呼ぶこと");
	if (it == particleGroups_.end()) {
		return;
	}
	for (uint32_t i = 0; i < count; ++i) {
		it->second.particles.push_back(MakeNewParticle(position, params));
	}
}


void ParticleManager::Update(float deltaTime) {
	// 今アクティブなカメラを基準にする(ビルボード用)
	const Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
	if (camera == nullptr) {
		return;
	}

	// ビルボード行列(全グループ・全粒で共通なので、ループの前に1回だけ作る)
	Matrix4x4 billboardMatrix = MakeIdentity4x4();
	if (useBillboard_) {
		billboardMatrix = Inverse(camera->GetViewMatrix());
		billboardMatrix.m[3][0] = 0.0f;
		billboardMatrix.m[3][1] = 0.0f;
		billboardMatrix.m[3][2] = 0.0f;
	}

	// ─── 二重ループ: 全グループ → グループ内の全粒 ───
	for (auto& pair : particleGroups_) {
		ParticleGroup& group = pair.second;
		group.numInstance = 0;   // 生きている粒を数え直す

		for (std::list<Particle>::iterator particleIterator = group.particles.begin();
			particleIterator != group.particles.end();) {

			Particle& particle = *particleIterator;

			// 寿命を過ぎた粒は、グループから外す
			if (particle.lifeTime <= particle.currentTime) {
				particleIterator = group.particles.erase(particleIterator);
				continue;
			}

			// Fieldの範囲内にいる粒には、加速度を与える(位置を動かす前に、速度を更新する)
			if (useField_ && Collision::IsCollision(accelerationField_.area, particle.transform.translate)) {
				particle.velocity += accelerationField_.acceleration * deltaTime;
			}

			// 動かす・経過時間を加算する
			particle.velocity += particle.acceleration * deltaTime;
			particle.transform.translate += particle.velocity * deltaTime;
			particle.currentTime += deltaTime;

			// 大きさを、寿命に合わせて変える
			// progress: 0.0(生まれた時)~ 1.0(消える時)
			// 大きさの割合: 1.0 から endScaleRatio へ、まっすぐ変わる
			const float progress = std::clamp(particle.currentTime / particle.lifeTime, 0.0f, 1.0f);
			const float scale = particle.startScale * (1.0f + (particle.endScaleRatio - 1.0f) * progress);
			particle.transform.scale = { scale, scale, scale };

			if (group.numInstance < kMaxInstance) {
				const float alpha = std::clamp(1.0f - (particle.currentTime / particle.lifeTime), 0.0f, 1.0f);

				Matrix4x4 worldMatrix;
				if (useBillboard_) {
					const Matrix4x4 scaleMatrix = MakeScaleMatrix(particle.transform.scale);
					const Matrix4x4 rotateZMatrix = MakeRotateZMatrix(particle.transform.rotate.z);
					const Matrix4x4 translateMatrix = MakeTranslateMatrix(particle.transform.translate);
					worldMatrix = Multiply(Multiply(Multiply(scaleMatrix, rotateZMatrix), billboardMatrix), translateMatrix);
				}
				else {
					worldMatrix = MakeAffineMatrix(
						particle.transform.scale, particle.transform.rotate, particle.transform.translate);
				}

				// このグループの配列に、先頭から詰めて書く
				group.instancingData[group.numInstance].world = worldMatrix;
				group.instancingData[group.numInstance].color = particle.color;
				group.instancingData[group.numInstance].color.w = alpha;

				++group.numInstance;//GPUに渡す粒の数を1つ増やす
			}

			++particleIterator;//粒のリストの、次の粒に移る
		}
	}
}


void ParticleManager::Draw() {
	const Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
	if (camera == nullptr) {
		return;
	}

	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// ─── 全グループで共通の設定(1回だけ) ───
	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Particle);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(1, camera->GetGPUVirtualAddress());   // カメラ (VS, b0)

	// ─── グループごとの設定と、DrawCall(1グループにつき1回なので、二重ループにはならない) ───
	for (auto& pair : particleGroups_) {
		ParticleGroup& group = pair.second;
		if (group.numInstance == 0) {
			continue;   // 生きている粒がなければ、描かない
		}

		commandList->SetGraphicsRootDescriptorTable(0, group.instancingSrvHandleGPU);   // 粒の配列 (VS, t0)
		commandList->SetGraphicsRootDescriptorTable(2,                                    // テクスチャ (PS, t0)
			TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(group.textureHandle)));

		commandList->DrawInstanced(6, group.numInstance, 0, 0);
	}
}
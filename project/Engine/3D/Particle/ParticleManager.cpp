#include"ParticleManager.h"
#include "Graphics/DirectXCommon.h"
#include "Graphics/PipelineManager.h"
#include "Graphics/SrvManager.h"
#include "Graphics/TextureManager.h"
#include "Camera/Camera.h"
#include "Camera/CameraManager.h"
#include "Math/Random.h"
#include "Collision/Collision.h"
#include "Base/FileUtility.h"
#include "Base/JsonTypes.h"
#include "Base/Logger.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iterator>
#include <numbers>
#ifdef USE_IMGUI
#include <imgui/imgui.h>
#endif

// 設計図のうち、保存する項目の一覧(項目を足したら、ここにも足す。ファイルにない項目は、初期値になる)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ParticleManager::ParticleGroupSettings,
	spawnRange, velocityMin, velocityMax, lifeTimeMin, lifeTimeMax, randomRotateZ,
	startSize, endSize, useRandomColor, startColor, endColor, blendMode,
	useRadialVelocity, radialSpeedMin, radialSpeedMax, gravity)

std::unique_ptr<ParticleManager> ParticleManager::sInstance_ = nullptr;

ParticleManager* ParticleManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<ParticleManager>(ConstructorKey());
	}
	return sInstance_.get();
}

void ParticleManager::Terminate() {
	sInstance_.reset();
}

ParticleManager::Particle ParticleManager::MakeNewParticle(const Vector3& translate, const ParticleGroupSettings& settings) {
	// 設計図の「範囲」から、この粒の値を、サイコロで決める(Random::Range は、min と max が逆でも動く)
	Particle particle;
	particle.transform.scale = { settings.startSize, settings.startSize, settings.startSize };   // 以後は、Updateが、毎フレーム計算し直す
	const float rotateZ = settings.randomRotateZ ? Random::Range(-std::numbers::pi_v<float>, std::numbers::pi_v<float>) : 0.0f;
	particle.transform.rotate = { 0.0f, 0.0f, rotateZ };
	particle.transform.translate = translate + Random::RangeVector3(-settings.spawnRange, settings.spawnRange);
	if (settings.useRadialVelocity) {
		// 横(XZ)は、ランダムな角度の方向へ、ランダムな速さ(上から見て、円形に広がる)。縦(Y)は、範囲から
		const float angle = Random::Range(0.0f, 2.0f * std::numbers::pi_v<float>);
		const float speed = Random::Range(settings.radialSpeedMin, settings.radialSpeedMax);
		particle.velocity = { std::cos(angle) * speed, Random::Range(settings.velocityMin.y, settings.velocityMax.y), std::sin(angle) * speed };
	}
	else {
		particle.velocity = Random::RangeVector3(settings.velocityMin, settings.velocityMax);
	}
	particle.color = { Random::Range(0.0f, 1.0f), Random::Range(0.0f, 1.0f), Random::Range(0.0f, 1.0f), 1.0f };
	// 寿命は、Updateで割り算に使うので、0以下にならないようにする
	particle.lifeTime = (std::max)(Random::Range(settings.lifeTimeMin, settings.lifeTimeMax), 0.001f);
	particle.currentTime = 0.0f;
	return particle;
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

void ParticleManager::CreateParticleGroup(const std::string& name, const std::string& textureFilePath, uint32_t maxInstance) {
	// 同じ名前は、2回作れない(Debugでは止まって知らせる。Releaseでは、2回目を無視する)
	assert(particleGroups_.find(name) == particleGroups_.end() && "同じ名前のパーティクルグループが、2回作られた");
	if (particleGroups_.find(name) != particleGroups_.end()) {
		return;
	}

	assert(maxInstance > 0 && "maxInstanceは、1以上にすること");

	// 新しい空のグループを、コンテナに登録する
	ParticleGroup& group = particleGroups_[name];
	group.capacity = (std::max)(maxInstance, 1u);

	// テクスチャを読み込む(同じパスなら、TextureManagerが、読み込み済みのものを返す)
	group.textureFilePath = textureFilePath;
	group.textureHandle = static_cast<int>(TextureManager::GetInstance()->Load(textureFilePath));

	// グループ専用の、粒の配列バッファ
	group.instancingResource = DirectXCommon::GetInstance()->CreateBufferResource(sizeof(ParticleForGPU) * group.capacity);
	group.instancingResource->Map(0, nullptr, reinterpret_cast<void**>(&group.instancingData));
	for (uint32_t i = 0; i < group.capacity; ++i) {
		group.instancingData[i].world = MakeIdentity4x4();
		group.instancingData[i].color = { 1.0f, 1.0f, 1.0f, 1.0f };
	}

	// SRVは、SrvManagerから空き番号をもらう(グループごとに、1個ずつ使う)
	auto* srvManager = SrvManager::GetInstance();
	group.srvIndex = srvManager->Allocate();
	srvManager->CreateSRVforStructuredBuffer(
		group.srvIndex, group.instancingResource.Get(), group.capacity, sizeof(ParticleForGPU));
	group.instancingSrvHandleGPU = srvManager->GetGPUDescriptorHandle(group.srvIndex);

}

void ParticleManager::RemoveParticleGroup(const std::string& name) {
	const auto it = particleGroups_.find(name);
	if (it == particleGroups_.end()) {
		return;   // 無い名前なら、何もしない
	}

	// SRVの番号を返す(GPUが使い終わるまで、SrvManager側で再利用を待ってくれる)
	SrvManager::GetInstance()->Free(it->second.srvIndex);

	// 粒の配列(instancingResource)は、ここで即座に解放される
	// 消す前に、GPUが使い終わっていること(PostDrawが毎フレームGPUを待つので、Updateの頭では安全)
	particleGroups_.erase(it);
}

void ParticleManager::Emit(const std::string& name, const Vector3& position, uint32_t count) {
	const auto it = particleGroups_.find(name);
	assert(it != particleGroups_.end() && "未登録のパーティクルグループ名。先にCreateParticleGroupを呼ぶこと");
	if (it == particleGroups_.end()) {
		return;
	}
	ParticleGroup& group = it->second;
	for (uint32_t i = 0; i < count; ++i) {
		// 上限に達していたら、新しい粒は出さない(出しても、配列に入らず、描かれない粒が溜まるだけなので)
		if (group.particles.size() >= group.capacity) {
			break;
		}
		group.particles.push_back(MakeNewParticle(position, group.settings));
	}
}

ParticleManager::ParticleGroupSettings& ParticleManager::GetSettings(const std::string& name) {
	const auto it = particleGroups_.find(name);
	assert(it != particleGroups_.end() && "未登録のパーティクルグループ名。先にCreateParticleGroupを呼ぶこと");
	return it->second.settings;
}

bool ParticleManager::SaveSettings(const std::string& path) {
	// { "version": 1, "groups": { "グループ名": { 設計図 }, ... } }
	nlohmann::json groups = nlohmann::json::object();
	for (const auto& pair : particleGroups_) {
		groups[pair.first] = pair.second.settings;   // 設計図 → JSON(項目の一覧は、ファイルの先頭の NLOHMANN_DEFINE_...)
	}
	nlohmann::json root;
	root["version"] = 1;
	root["groups"] = groups;

	// 2は、字下げの幅(人が読みやすいように、整えて書く)
	return FileUtility::SaveTextFile(path, root.dump(2));
}

bool ParticleManager::LoadSettings(const std::string& path) {
	std::string text;
	if (!FileUtility::LoadTextFile(path, text)) {
		Logger::Log("ParticleManager: 設計図のファイルを読めませんでした。初期値のまま動きます: " + path + "\n");
		return false;
	}

	// 3つ目の引数 false = 形が壊れていても、例外を投げずに、「捨てられた」印を返す
	const nlohmann::json root = nlohmann::json::parse(text, nullptr, false);
	if (root.is_discarded() || !root.is_object() || !root.contains("groups") || !root["groups"].is_object()) {
		Logger::Log("ParticleManager: 設計図のファイルの形が正しくありません。初期値のまま動きます: " + path + "\n");
		return false;
	}

	for (const auto& item : root["groups"].items()) {
		const auto groupIterator = particleGroups_.find(item.key());
		if (groupIterator == particleGroups_.end()) {
			// アプリが作っていないグループ(古いファイルなど)は、無視する
			Logger::Log("ParticleManager: ファイルにあるグループ「" + item.key() + "」は、作られていないので無視しました\n");
			continue;
		}
		try {
			groupIterator->second.settings = item.value().get<ParticleGroupSettings>();   // JSON → 設計図
		}
		catch (const nlohmann::json::exception& exception) {
			Logger::Log("ParticleManager: グループ「" + item.key() + "」の設計図を読めませんでした(そのグループは、変えません): " + exception.what() + "\n");
		}
	}
	return true;
}

void ParticleManager::DrawImGui() {
#ifdef USE_IMGUI
	// 設計図の保存・読み込み(ファイルの場所は、settingsFilePath)
	ImGui::Text("Settings file: %s", settingsFilePath.c_str());
	if (ImGui::Button("Save Settings")) {
		settingsMessage_ = SaveSettings(settingsFilePath) ? "Saved" : "Save failed (see log)";
	}
	ImGui::SameLine();
	if (ImGui::Button("Load Settings")) {
		settingsMessage_ = LoadSettings(settingsFilePath) ? "Loaded" : "Load failed (see log)";
	}
	if (!settingsMessage_.empty()) {
		ImGui::Text("%s", settingsMessage_.c_str());
	}

	for (auto& pair : particleGroups_) {
		ParticleGroup& group = pair.second;
		ParticleGroupSettings& settings = group.settings;

		ImGui::PushID(pair.first.c_str());   // 名前をIDにする(同じ項目名が、グループごとに並ぶため)
		if (ImGui::CollapsingHeader(pair.first.c_str())) {
			ImGui::Text("Alive: %zu / %u", group.particles.size(), group.capacity);

			ImGui::Text("-- At spawn (new particles only) --");
			ImGui::DragFloat3("Spawn Range", &settings.spawnRange.x, 0.01f, 0.0f, 100.0f);
			ImGui::DragFloat3("Velocity Min", &settings.velocityMin.x, 0.01f, -100.0f, 100.0f);
			ImGui::DragFloat3("Velocity Max", &settings.velocityMax.x, 0.01f, -100.0f, 100.0f);
			ImGui::DragFloatRange2("Life Time", &settings.lifeTimeMin, &settings.lifeTimeMax, 0.01f, 0.01f, 60.0f);
			ImGui::Checkbox("Random Rotate Z", &settings.randomRotateZ);
			ImGui::Checkbox("Radial Velocity (XZ circle)", &settings.useRadialVelocity);
			if (settings.useRadialVelocity) {
				ImGui::DragFloatRange2("Radial Speed", &settings.radialSpeedMin, &settings.radialSpeedMax, 0.01f, 0.0f, 100.0f);
			}

			ImGui::Text("-- While alive --");
			ImGui::DragFloat3("Gravity", &settings.gravity.x, 0.1f, -100.0f, 100.0f);

			ImGui::Text("-- Over life (affects living particles too) --");
			ImGui::DragFloat("Start Size", &settings.startSize, 0.01f, 0.0f, 20.0f);
			ImGui::DragFloat("End Size", &settings.endSize, 0.01f, 0.0f, 20.0f);
			ImGui::Checkbox("Random Color", &settings.useRandomColor);
			ImGui::ColorEdit4("Start Color", &settings.startColor.x);
			ImGui::ColorEdit4("End Color", &settings.endColor.x);

			ImGui::Text("-- Draw --");
			static constexpr const char* kBlendModeNames[] = { "None", "Normal", "Add", "Subtract", "Multiply", "Screen" };
			static_assert(std::size(kBlendModeNames) == kCountOfBlendMode, "BlendModeの数と、名前の数が違う");
			int blend = static_cast<int>(settings.blendMode);
			if (ImGui::Combo("Blend Mode", &blend, kBlendModeNames, kCountOfBlendMode)) {
				settings.blendMode = static_cast<BlendMode>(blend);
			}
		}
		ImGui::PopID();
	}
#endif
}


void ParticleManager::Update(float deltaTime) {
	// ビルボード(板をカメラのほうへ向ける)は、ここではやらない
	// カメラによって向きが変わるので、描くとき(Particle.VS.hlsl)に、視点ごとに行う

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

			// グループの重力(位置を動かす前に、速度を更新する。上へ飛んだ粒は、だんだん落ちてくる = 弧を描く)
			particle.velocity += group.settings.gravity * deltaTime;

			// 動かす・経過時間を加算する
			particle.transform.translate += particle.velocity * deltaTime;
			particle.currentTime += deltaTime;

			if (group.numInstance < group.capacity) {
				// 寿命の進み具合(0〜1)で、設計図の「始まり」と「終わり」の間を、なめらかにつなぐ(毎フレーム計算するので、ImGuiの変更がすぐ効く)
				const ParticleGroupSettings& settings = group.settings;
				const float t = std::clamp(particle.currentTime / particle.lifeTime, 0.0f, 1.0f);
				const float size = std::lerp(settings.startSize, settings.endSize, t);
				particle.transform.scale = { size, size, size };
				const float alpha = std::clamp(std::lerp(settings.startColor.w, settings.endColor.w, t), 0.0f, 1.0f);
				// 色: ランダムなら、生まれたときの色のまま。そうでなければ、始まり → 終わり
				Vector4 color = particle.color;
				if (!settings.useRandomColor) {
					color.x = std::lerp(settings.startColor.x, settings.endColor.x, t);
					color.y = std::lerp(settings.startColor.y, settings.endColor.y, t);
					color.z = std::lerp(settings.startColor.z, settings.endColor.z, t);
				}

				Matrix4x4 worldMatrix;
				if (useBillboard_) {
					const Matrix4x4 scaleMatrix = MakeScaleMatrix(particle.transform.scale);
					const Matrix4x4 rotateZMatrix = MakeRotateZMatrix(particle.transform.rotate.z);
					const Matrix4x4 translateMatrix = MakeTranslateMatrix(particle.transform.translate);
					worldMatrix = Multiply(Multiply(scaleMatrix, rotateZMatrix), translateMatrix);   // カメラの向きは入れない(向きは、頂点シェーダーが、視点ごとに決める)
				}
				else {
					worldMatrix = MakeAffineMatrix(
						particle.transform.scale, particle.transform.rotate, particle.transform.translate);
				}

				// このグループの配列に、先頭から詰めて書く
				group.instancingData[group.numInstance].world = worldMatrix;
				group.instancingData[group.numInstance].color = color;
				group.instancingData[group.numInstance].color.w = alpha;
				group.instancingData[group.numInstance].useBillboard = useBillboard_ ? 1u : 0u;

				++group.numInstance;//GPUに渡す粒の数を1つ増やす
			}

			++particleIterator;//粒のリストの、次の粒に移る
		}
	}
}


void ParticleManager::Draw(const Camera& camera) {
	auto commandList = DirectXCommon::GetInstance()->GetCommandList().Get();

	// ─── 全グループで共通の設定(1回だけ) ───
	PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Particle);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->SetGraphicsRootConstantBufferView(1, camera.GetGPUVirtualAddress());   // カメラ (VS, b0)

	// ─── グループごとの設定と、DrawCall ───
	for (auto& pair : particleGroups_) {
		ParticleGroup& group = pair.second;
		if (group.numInstance == 0) {
			continue;   // 生きている粒がなければ、描かない
		}

		// このグループのブレンドで、PSOを選ぶ(前のグループと同じブレンドなら、何もしない。違うときは、PSOの差し替えだけ)
		PipelineManager::GetInstance()->Bind(commandList, PipelineKind::Particle, group.settings.blendMode);
		commandList->SetGraphicsRootDescriptorTable(0, group.instancingSrvHandleGPU);   // 粒の配列 (VS, t0)
		commandList->SetGraphicsRootDescriptorTable(2,                                    // テクスチャ (PS, t0)
			TextureManager::GetInstance()->GetSRVHandle(static_cast<uint32_t>(group.textureHandle)));

		commandList->DrawInstanced(6, group.numInstance, 0, 0);
	}
}
#include "RenderSystem.h"
#include <algorithm>
#include <cassert>
#include "2D/SpriteBatcher.h"
#include "3D/Model/ModelBatcher.h"
#include "3D/Model/Object3DManager.h"
#include "3D/Particle/ParticleManager.h"
#include "3D/Primitive/LineDrawer.h"
#include "Base/Logger.h"
#include "Camera/Camera.h"
#include "Camera/CameraManager.h"

std::unique_ptr<RenderSystem> RenderSystem::sInstance_ = nullptr;

RenderSystem* RenderSystem::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::make_unique<RenderSystem>(ConstructorKey());
	}
	return sInstance_.get();
}

void RenderSystem::Terminate() {
	sInstance_.reset();
}

void RenderSystem::Register(Renderable* renderable) {
	assert(renderable != nullptr);
	assert(std::find(renderables_.begin(), renderables_.end(), renderable) == renderables_.end()
		&& "同じ Renderable を、2回登録しました");
	renderables_.push_back(renderable);
}

void RenderSystem::Unregister(Renderable* renderable) {
	// Terminate済みなら、一覧ごと無くなっているので、何もしない(GetInstanceを呼ぶと、作り直してしまう)
	if (sInstance_ == nullptr) {
		return;
	}
	auto& list = sInstance_->renderables_;
	list.erase(std::remove(list.begin(), list.end(), renderable), list.end());
}

void RenderSystem::Render() {
	// 「描いてほしい」リストを、1フレームに1回だけ作る(視点が増えても、リストは共通)
	Object3DManager::GetInstance()->SubmitAll();

	// 画面の視点 = アクティブカメラ
	const Camera* camera = CameraManager::GetInstance()->GetActiveCamera();
	assert(camera != nullptr && "CameraManagerにカメラを登録してください");
	if (camera != nullptr) {
		RenderView(*camera);
	}
	else {
		Logger::Log("RenderSystem: カメラが未設定のため、3Dの描画をスキップしました\n");
	}

	RenderOverlay();   // カメラがなくても、2Dと線は描く(今までと同じ)
}

void RenderSystem::DrawRenderables(const Camera& camera, RenderPhase phase) {
	for (Renderable* renderable : renderables_) {
		if (renderable->GetPhase() == phase && renderable->isVisible) {
			renderable->Draw(camera);
		}
	}
}

void RenderSystem::RenderView(const Camera& camera) {
	// Renderable を、フェーズの順に描く(背景 → 不透明)
	DrawRenderables(camera, RenderPhase::Background);
	DrawRenderables(camera, RenderPhase::Opaque);

	// 3D(Opaque → AlphaTest → Transparent)
	ModelBatcher::GetInstance()->Flush(camera);

	// パーティクル(今は、まだアクティブカメラで描く。視点ごとのカメラで描くようにするのは、あとの段階)
	ParticleManager::GetInstance()->Draw();
}

void RenderSystem::RenderOverlay() {
	// 2Dを、3Dのあとに描く(必ず、手前に出る)
	SpriteBatcher::GetInstance()->Flush();

	// デバッグ線
	LineDrawer::GetInstance()->Draw();
}

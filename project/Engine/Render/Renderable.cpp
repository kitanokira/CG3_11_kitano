#include "Renderable.h"
#include "RenderSystem.h"

Renderable::Renderable(RenderPhase phase) : phase_(phase) {
	RenderSystem::GetInstance()->Register(this);
}

Renderable::~Renderable() {
	RenderSystem::Unregister(this);   // static。RenderSystem が先に消えていたら、何もしない
}

#include "SpriteBatcher.h"
#include "Sprite.h"
#include <cassert>

std::unique_ptr<SpriteBatcher> SpriteBatcher::sInstance_ = nullptr;

SpriteBatcher* SpriteBatcher::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = std::unique_ptr<SpriteBatcher>(new SpriteBatcher());
	}
	return sInstance_.get();
}

void SpriteBatcher::Terminate() {
	sInstance_.reset();
}

void SpriteBatcher::Reset() {
	sprites_.clear();
}

void SpriteBatcher::Submit(Sprite* sprite) {
	assert(sprite != nullptr);

	// ここでは貯めるだけ。実際に描くのはFlush
	sprites_.push_back(sprite);
}

void SpriteBatcher::Flush() {
	// ここで、貯めたスプライトを登録順に描く
	for (Sprite* sprite : sprites_) {
		sprite->DrawImmediate();
	}
	sprites_.clear();
}
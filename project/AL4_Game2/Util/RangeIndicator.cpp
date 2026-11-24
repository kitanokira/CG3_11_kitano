#include"RangeIndicator.h"
#include "GameUtil.h"
#include "../GameConfig.h"

void RangeIndicator::Initialize(ObjModel* circleModel, ObjModel* squearModel) {
	CreateShapes(circles_,circleModel,IndicatorConfig::kMaxCircles);
	CreateShapes(lines_,squearModel,IndicatorConfig::kMaxLines);
}

void RangeIndicator::Reset() {
	HideUsed(circles_);
	HideUsed(lines_);
}

void RangeIndicator::DrawCircle(const Vector3& center, float radius, const Vector4& color) {
	Object3D* circle = TakeNext(circles_,color);
	if (circle == nullptr) {
		return; //上限に達しているので表示しない。
	}

	//円のモデルは半径なので、拡大率=半径
	circle->transform.scale_ = { radius,1.0f,radius };
	circle->transform.translation_ = { center.x,IndicatorConfig::kHeight,center.z };
}

void RangeIndicator::DrawLine(const Vector3& start, const Vector3& direction, float length, float width, const Vector4& color) {
	Object3D* line = TakeNext(lines_,color);
	if (line == nullptr) {
		return; //上限に達しているため表示しない。
	}

	// 正方形のモデルは、中心から端まで1。なので、拡大率 = 幅・長さの半分
	// 正方形の中心は、帯の真ん中(始まりの点から、長さの半分だけ進んだ所)に置く
	const Vector3 flatDirection = GameUtil::Flatten(direction);
	const Vector3 middle = start + flatDirection * (length * 0.5f);
	line->transform.scale_ = { width * 0.5f,1.0f,length * 0.5f };
	line->transform.rotation_ = {0.0f,GameUtil::DirectionToYaw(flatDirection),0.0f};
	line->transform.translation_ = { middle.x,IndicatorConfig::kHeight,middle.z };
}

void RangeIndicator::CreateShapes(ShapeList& list,ObjModel*model,size_t count) {
	list.objects.clear();
	list.objects.reserve(count);
	for (size_t i = 0; i < count; ++i) {
		auto object = std::make_unique<Object3D>(model);
		object->isVisible = false;

		//各固有にマテリアルを取得
		Material& material = object->CreateOwnMaterial();
		material.SetLightingMode(LightingMode::None);

		list.objects.push_back(std::move(object));
	}
	list.usedCount = 0;
}

void RangeIndicator::HideUsed(ShapeList& list) {
	// 前のフレームに使った分だけ隠して、また先頭から使えるようにする
	for (size_t i = 0; i < list.usedCount; ++i) {
		list.objects[i]->isVisible = false;
	}
	list.usedCount = 0;
}

Object3D* RangeIndicator::TakeNext(ShapeList& list,const Vector4& color) {
	if (list.usedCount>=list.objects.size()) {
		return nullptr;
	}

	Object3D* object = list.objects[list.usedCount].get();
	++list.usedCount;

	object->isVisible = true;
	object->GetMaterial()->SetColor(color);   // α が 1 より小さいと、エンジンが自動で半透明として描く
	return object;
}
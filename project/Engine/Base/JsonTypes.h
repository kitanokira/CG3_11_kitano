#pragma once
#include <nlohmann/json.hpp>
#include "Graphics/Pipeline/BlendMode.h"
#include "Math/Vector.h"

// エンジンの基本の型を、JSON と相互に変換する(nlohmann/json が、自動で見つけて使う)
// 保存・読み込みを書く .cpp から include する(nlohmann/json.hpp は大きいので、ヘッダー(.h)からは include しない)
//   Vector3 / Vector4 ⇔ [x, y, z] / [x, y, z, w]
//   BlendMode          ⇔ "Normal" / "Add" など(人が読んで、直接書き換えられるように、数字ではなく名前にする)

inline void to_json(nlohmann::json& json, const Vector3& value) {
	json = nlohmann::json::array({ value.x, value.y, value.z });
}
inline void from_json(const nlohmann::json& json, Vector3& value) {
	value.x = json.at(0).get<float>();
	value.y = json.at(1).get<float>();
	value.z = json.at(2).get<float>();
}

inline void to_json(nlohmann::json& json, const Vector4& value) {
	json = nlohmann::json::array({ value.x, value.y, value.z, value.w });
}
inline void from_json(const nlohmann::json& json, Vector4& value) {
	value.x = json.at(0).get<float>();
	value.y = json.at(1).get<float>();
	value.z = json.at(2).get<float>();
	value.w = json.at(3).get<float>();
}

// 知らない名前が書かれていたときは、最初の項目(Normal)になる。None(何も描かれない)にならないよう、Normal を先頭にしている
NLOHMANN_JSON_SERIALIZE_ENUM(BlendMode, {
	{ kBlendModeNormal, "Normal" },
	{ kBlendModeNone, "None" },
	{ kBlendModeAdd, "Add" },
	{ kBlendModeSubtract, "Subtract" },
	{ kBlendModeMultiply, "Multiply" },
	{ kBlendModeScreen, "Screen" },
})

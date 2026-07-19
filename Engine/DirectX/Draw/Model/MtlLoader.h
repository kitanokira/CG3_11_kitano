#pragma once
#include <string>
#include <unordered_map>
#include"../../../Math/Transform.h"

std::unordered_map<std::string, ObjMaterialData> LoadMaterialTemplateFile(const std::string& directoryPath,
    const std::string& filename);
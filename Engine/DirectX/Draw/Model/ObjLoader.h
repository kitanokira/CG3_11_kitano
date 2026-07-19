#pragma once
#include <string>
#include"../../../Math/Transform.h"

ModelData LoadObjFile(
    const std::string& directoryPath,
    const std::string& filename
);
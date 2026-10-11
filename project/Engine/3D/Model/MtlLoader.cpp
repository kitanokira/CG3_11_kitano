#include"MtlLoader.h"
#include <cassert>
#include <fstream>
#include <sstream>


std::unordered_map<std::string, ObjMaterialData> LoadMaterialTemplateFile(const std::string& directoryPath,
	const std::string& filename) {

	//=======変数の宣言
	std::unordered_map<std::string, ObjMaterialData> materials;//構築するMaterialData

	ObjMaterialData currentMaterial;
	std::string currentMaterialName;

	std::string line;//ファイルから読み込ん１行を格納するもの
	//=======ファイルを開く
	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());//読み込めなかったら止める

	//=======ファイルを読み込み、MatrialDataを構築
	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);//文字列を分解しながら読むためのクラス　空白を区切り文字として読む
		s >> identifier;//先頭の識別子を読む

        // Material開始
        if (identifier == "newmtl") {
            // 直前のMaterialを保存
            if (!currentMaterialName.empty()) {
                materials[currentMaterialName] = currentMaterial;
            }

            currentMaterial = ObjMaterialData{};
            s >> currentMaterialName;
        }

        // テクスチャ
        else if (identifier == "map_Kd") {
            std::string textureFilename;
            s >> textureFilename;

            currentMaterial.textureFilePath =
                directoryPath + "/" + textureFilename;
        }

        // 光沢の鋭さ
        else if (identifier == "Ns") {
            s >> currentMaterial.shininess;
        }

        // ベースの色(αは d で別に読むので、rgbだけ上書きする)
        else if (identifier == "Kd") {
            s >> currentMaterial.diffuseColor.x
                >> currentMaterial.diffuseColor.y
                >> currentMaterial.diffuseColor.z;
        }

        // ハイライトの色
        else if (identifier == "Ks") {
            s >> currentMaterial.specularColor.x
                >> currentMaterial.specularColor.y
                >> currentMaterial.specularColor.z;
        }

        // 不透明度(1.0が不透明)
        else if (identifier == "d") {
            s >> currentMaterial.diffuseColor.w;
        }
    }

    // 最後のMaterialも保存
    if (!currentMaterialName.empty()) {
        materials[currentMaterialName] = currentMaterial;
    }

    return materials;
}
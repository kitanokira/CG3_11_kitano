#include"MtlLoader.h"
#include <cassert>
#include <fstream>
#include <sstream>


ObjMaterialData LoadMaterialTemplateFile(const std::string& directoryPath,
	const std::string& filename) {

	//=======変数の宣言
	ObjMaterialData materialData;//構築するMaterialData
	std::string line;//ファイルから読み込ん１行を格納するもの
	//=======ファイルを開く
	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());//読み込めなかったら止める

	//=======ファイルを読み込み、MatrialDataを構築
	while (std::getline(file, line)) {
		std::string identifier;
		std::istringstream s(line);//文字列を分解しながら読むためのクラス　空白を区切り文字として読む
		s >> identifier;//先頭の識別子を読む

		if (identifier == "map_Kd") {
			std::string textureFilename;
			s >> textureFilename;
			//連結してファイルパスにする
			materialData.textrueFilePath = directoryPath + "/" + textureFilename;
		}
	}
	return materialData;
}
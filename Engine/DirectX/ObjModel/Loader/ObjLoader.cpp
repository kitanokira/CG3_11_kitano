#include "ObjLoader.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include"MtlLoader.h"

ModelData LoadObjFile(
	const std::string& directoryPath,
	const std::string& filename) {

	//======必要な変数宣言
	ModelData modelData;//構築するモデルデータ

	std::unordered_map<std::string, ObjMaterialData> materials;

	MeshData currentMesh;
	bool hasCurrentMesh = false;

	std::vector<Vector4>positions;//位置
	std::vector<Vector3>normals;//法線
	std::vector<Vector2>texcoords;//テクスチャ座標
	std::string line;//ファイルから読み込ん１行を格納するもの

	//=======ファイルを開く
	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());//読み込めなかったら止める

	//=======ファイルを読み込み、ModelDataを構築
	while (std::getline(file, line)) {//getlineはStreamから一行読んでstd::Stringに格納する関数
		std::string identifier;
		std::istringstream s(line);//文字列を分解しながら読むためのクラス　空白を区切り文字として読む
		s >> identifier;//先頭の識別子を読む

		if (identifier == "v") {//位置
			Vector4 position;
			s >> position.x >> position.y >> position.z;
			position.w = 1.0f;
			// x反転（右手系→左手系）
			position.z *= -1.0f;
			positions.push_back(position);
		}
		else if (identifier == "vt") {//頂点テクスチャ座標
			Vector2 texcoord;
			s >> texcoord.x >> texcoord.y;
			texcoord.y = 1.0f - texcoord.y;
			texcoords.push_back(texcoord);
		}
		else if (identifier == "vn") {//頂点法線
			Vector3 normal;
			s >> normal.x >> normal.y >> normal.z;
			normal.z *= -1.0f;
			normals.push_back(normal);
		}
		else if (identifier == "f") {//面
			VertexData triangle[3];

			//面は三角形限定その他は未対応
			for (int32_t faceVertex = 0; faceVertex < 3; faceVertex++) {
				std::string vertexDefinition;
				s >> vertexDefinition;
				//頂点の要素へのIndexは[位置/UV/法線]で格納されているので、分解してIndexを取得する
				std::istringstream v(vertexDefinition);
				uint32_t elementIndices[3];

				for (int32_t element = 0; element < 3; ++element) {
					std::string index;
					std::getline(v, index, '/');//区切りでIndexを読んでいく
					if (!index.empty()) {
						elementIndices[element] = std::stoi(index);
					}
					else {
						elementIndices[element] = 0;
					}
				}

				//要素のIndexから、実際の要素の値を取得して、頂点を構築する
				Vector4 position = positions[elementIndices[0] - 1];
				Vector2 texcoord = { 0.0f, 0.0f };
				if (elementIndices[1] > 0) {
					texcoord = texcoords[elementIndices[1] - 1];
				}
				else {
					texcoord = { 0.0f, 0.0f };
				}
				Vector3 normal = { 0.0f, 0.0f, 0.0f };
				if (elementIndices[2] > 0) {
					normal = normals[elementIndices[2] - 1];
				}

				triangle[faceVertex] = { position,texcoord,normal };
			}
			//頂点を逆順で登録することで、周り順を逆にする
			currentMesh.vertices.push_back(triangle[2]);
			currentMesh.vertices.push_back(triangle[1]);
			currentMesh.vertices.push_back(triangle[0]);
		}
		//============================
	   // mtllib
	   //============================
		else if (identifier == "mtllib") {//mtlファイル読み込み
			//materialTemplateLibraryファイルの名前を取得する
			std::string materialFilename;
			s >> materialFilename;
			//基本的にobjファイルと同一階層にmtlは存在するので、ディレクトリ名とファイル名を渡す
			materials =
				LoadMaterialTemplateFile(directoryPath, materialFilename);

		}
		//============================
		// usemtl
		//============================
		else if (identifier == "usemtl") {

			// 前のMeshを保存
			if (hasCurrentMesh) {
				modelData.meshes.push_back(currentMesh);
			}

			// 新しいMesh開始
			currentMesh = MeshData{};

			std::string materialName;
			s >> materialName;

			currentMesh.material = materials.at(materialName);

			hasCurrentMesh = true;
		}
	}

	// 最後のMeshを保存
	if (hasCurrentMesh) {
		modelData.meshes.push_back(currentMesh);
	}


	return modelData;
}
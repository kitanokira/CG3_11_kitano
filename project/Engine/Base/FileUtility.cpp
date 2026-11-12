#include "FileUtility.h"
#include "Base/Logger.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

namespace FileUtility {

	bool SaveTextFile(const std::string& path, const std::string& text) {
		const std::filesystem::path filePath(path);

		// 保存先のフォルダがなければ、フォルダごと作る(すでにあれば、何もしない)
		if (filePath.has_parent_path()) {
			std::error_code errorCode;   // 例外ではなく、エラーコードで受け取る(失敗しても止めない)
			std::filesystem::create_directories(filePath.parent_path(), errorCode);
			if (errorCode) {
				Logger::Log("FileUtility: フォルダを作れませんでした: " + filePath.parent_path().string() + "\n");
				return false;
			}
		}

		// 改行コードが勝手に変わらないよう、バイナリで書く
		std::ofstream file(filePath, std::ios::binary | std::ios::trunc);
		if (!file) {
			Logger::Log("FileUtility: ファイルを開けませんでした(書き込み): " + path + "\n");
			return false;
		}
		file.write(text.data(), static_cast<std::streamsize>(text.size()));
		if (!file) {
			Logger::Log("FileUtility: 書き込みに失敗しました: " + path + "\n");
			return false;
		}
		return true;
	}

	bool LoadTextFile(const std::string& path, std::string& outText) {
		std::ifstream file(std::filesystem::path(path), std::ios::binary);
		if (!file) {
			Logger::Log("FileUtility: ファイルを開けませんでした(読み込み): " + path + "\n");
			return false;
		}
		std::ostringstream buffer;
		buffer << file.rdbuf();
		outText = buffer.str();
		return true;
	}

}

#pragma once
#include <memory>
#include <vector>

// 使い回し用の置き場(オブジェクトプール)。
// 弾や敵を、最初にまとめて作っておき、消えたら「空き」に戻して、次の出番で使い回す。
//   ・ゲーム中に作ったり壊したりしないので、軽い(作るたびに、GPU用のバッファを確保しなくて済む)
//   ・中身が壊れないので、ほかのクラスが持っているポインタが、無効にならない(泡 → 敵 のポインタなど)
// T には、bool IsActive() const を持つクラスを入れる(false = 空いている)。
template <class T>
class ObjectPool {
public:
	// count 個を、同じ引数で作っておく(シーンの Initialize で、1回だけ呼ぶ)
	template <class... Args>//可変長テンプレート引数　0個でもいい
	void Create(size_t count, const Args&... args) {
		objects_.reserve(count);
		for (size_t i = 0; i < count; ++i) {
			objects_.push_back(std::make_unique<T>(args...));
		}
	}

	// 空いているものを1つ探す(全部が使用中なら nullptr)
	T* FindInactive() {
		for (const auto& object : objects_) {
			if (!object->IsActive()) {
				return object.get();
			}
		}
		return nullptr;
	}

	// 使用中の数
	size_t CountActive() const {
		size_t count = 0;
		for (const auto& object : objects_) {
			if (object->IsActive()) {
				++count;
			}
		}
		return count;
	}

	// 範囲for文で回せるようにする。使い方: for (const auto& enemy : enemies_) { enemy->Update(...); }
	auto begin() { return objects_.begin(); }
	auto end() { return objects_.end(); }
	auto begin() const { return objects_.begin(); }
	auto end() const { return objects_.end(); }

private:
	std::vector<std::unique_ptr<T>> objects_;
};

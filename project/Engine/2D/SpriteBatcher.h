#pragma once
#include <memory>
#include <vector>

class Sprite;

/// <summary>
/// スプライトの描画を手配するクラス
/// Submitで「描いてほしい」を貯め、EndFrameのFlushで、3Dのあとに、登録順にまとめて描く
/// (ModelBatcherの2D版。2Dが必ず3Dの上に重なるようにするための仕組み)
/// </summary>
class SpriteBatcher
{
public:
	static SpriteBatcher* GetInstance();
	static void Terminate();

	/// <summary>
	/// 毎フレームの頭に呼ぶ(貯めた注文を空にする)
	/// </summary>
	void Reset();

	/// <summary>
	/// 「このスプライトを、描いてほしい」という注文を出す(その場では描かない)
	/// スプライトは、EndFrameまで生きている必要がある
	/// </summary>
	void Submit(Sprite* sprite);

	/// <summary>
	/// 貯めた注文を、登録順にまとめて描く(Engine::EndFrameから呼ばれる)
	/// </summary>
	void Flush();

private:
	static std::unique_ptr<SpriteBatcher> sInstance_;

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class SpriteBatcher;
	};
	explicit SpriteBatcher(ConstructorKey) {}

private:
	~SpriteBatcher() = default;
	SpriteBatcher(const SpriteBatcher&) = delete;
	SpriteBatcher& operator=(const SpriteBatcher&) = delete;
	friend std::default_delete<SpriteBatcher>; // unique_ptrがprivateデストラクタを呼べるようにする

	// 描いてほしいスプライトの受付表(所有はしない、ただのポインタ)
	std::vector<Sprite*> sprites_;
};

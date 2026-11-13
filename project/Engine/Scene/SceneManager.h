#pragma once
#include <memory>
#include <string>
#include "Scene/BaseScene.h"
#include "Scene/AbstractSceneFactory.h"

// シーンの管理(エンジン側)。今のシーンを1つ持って、更新・描画・切り替えを行う(Stateパターン)。
// ゲーム内に1つあればよいので、シングルトンにしている(どのシーンからも、GetInstance()で呼べる)。
class SceneManager {
public:
	static SceneManager* GetInstance();
	// 終了処理(最後のシーンを、Finalizeして解放する。DirectXCommonより前に呼ぶこと)
	static void Terminate();

	void Update();     // 予約があれば切り替え → 今のシーンのUpdate
	void Draw();       // 今のシーンのDraw

	// ImGuiの「Scenes」窓(工場の一覧をボタンにして、押すとそのシーンへ切り替える。今のシーンを押すと、やり直し)。
	// 出すかどうかはアプリが決める(呼んだときだけ出る)。Game::Update()より前に呼ぶと、押したフレームで切り替わる。
	// USE_IMGUIがない構成では、何もしない
	void DrawImGui();

	// シーン工場を渡す(SceneManagerが所有する。最初のChangeSceneより前に、1回呼ぶこと)
	void SetSceneFactory(std::unique_ptr<AbstractSceneFactory> sceneFactory) { sceneFactory_ = std::move(sceneFactory); }

	// シーン名を指定して、次のシーンを予約する(工場に生成させる)。
	// 切り替えは、次のUpdateの頭で行う(Updateの途中で、今のシーンが消えないため)
	void ChangeScene(const std::string& sceneName);

	// 今のシーン名(まだ1つも切り替わっていなければ、空)
	const std::string& GetCurrentSceneName() const { return currentSceneName_; }

public:
	// make_uniqueで作るための鍵(作れるのは自分のクラスだけ。外からは作れないので、実質privateと同じ。Passkey Idiom)
	class ConstructorKey {
	private:
		ConstructorKey() = default;
		friend class SceneManager;
	};
	explicit SceneManager(ConstructorKey) {}

private:
	~SceneManager();   // 最後のシーンのFinalizeと解放
	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;
	friend std::default_delete<SceneManager>;
	static std::unique_ptr<SceneManager> sInstance_;

	std::unique_ptr<BaseScene> scene_;      // 今のシーン(所有する)
	std::unique_ptr<BaseScene> nextScene_;  // 次のシーン(予約)
	std::string currentSceneName_;          // 今のシーンの名前
	std::string nextSceneName_;             // 予約したシーンの名前(切り替えたときに、currentSceneName_へ移す)
	std::unique_ptr<AbstractSceneFactory> sceneFactory_;  // シーン工場(所有する。具体的な中身は、アプリ側が決める)
};

#pragma once
#include <Engine.h>

// タイトルシーン(アプリ側)。ENTERキーで、GamePlaySceneへ移る
class TitleScene : public BaseScene {
public:
	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	std::unique_ptr<Sprite> sprite_;   // タイトル画面の画像(unique_ptrなので、シーンが消えるときに自動で解放される)
};

#pragma once

// 前方宣言（どんなシーンがあるか定義）
enum class SceneID {
	kUnknown = 0,
	kTitle,
	kGame,
	kResult,
};

class BaseScene {
public:
	virtual ~BaseScene() = default;
	virtual void Initialize() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;
	virtual bool IsFinished() const {
		return false;
	}
	virtual bool IsReloadRequested() const {
		return false;
	}
	// 次のシーンを返す
	virtual SceneID GetNextScene() const {
		return SceneID::kUnknown;
	}

};
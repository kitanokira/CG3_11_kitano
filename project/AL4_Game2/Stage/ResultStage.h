#pragma once
#include <Engine.h>

// リザルト画面の背景と演出の、共通の形(親クラス)。
// - クリア用(ClearStage)とゲームオーバー用(GameOverStage・これから)が、これを継承する
// - ResultScene は、結果を見てどちらか1つを作り、この形のまま呼ぶだけ
//   (シーンの中に「クリアならこれ、ゲームオーバーならこれ」の分岐を並べないため)
// - 呼ぶのは1フレームに数回だけなので、仮想関数の負担は気にしなくてよい
class ResultStage {
public:
	virtual ~ResultStage() = default;

	/// <summary>
	/// 最初に1回だけ: 背景と演出を置く
	/// </summary>
	/// <param name="camera">動かすカメラ(持ち主ではない。シーンが持ち、CameraManager に登録したもの)</param>
	virtual void Initialize(Camera* camera) = 0;

	// 毎フレーム: 動かす
	virtual void Update(float deltaTime) = 0;

	// 毎フレーム: 画像(スプライト)の描く注文を出す。3D はエンジンが描くので、ここには書かない
	virtual void Draw() = 0;

	// 演出が終わったか(ResultScene は、true になってから、ボタンを出して入力を受け付ける)
	// - 待たせる演出がないクラスは、書かなくてよい(いつも true)
	virtual bool IsReady() const { return true; }

#ifdef USE_IMGUI
	// 確認用: 置き方をいじる
	virtual void DrawImGui() {}
#endif
};

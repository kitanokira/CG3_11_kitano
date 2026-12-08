#pragma once
#include <Engine.h>
#include "StageConfig.h"

// 海の背景(海・空・太陽・船)。タイトルとリザルトで共用する。
// - 自分の仕事は、背景を置くことと、船をゆらす・進めることだけ。シーンは Initialize / Update を呼ぶだけ
// - 場面ごとに違う置き方(カメラ・船・太陽)は、Initialize に SeaStageSettings で渡す(例: TitleStageConfig::kSettings)
// - 海(Water)・空(Skysphere)・太陽と船(Object3D)は、作るだけでエンジンが毎フレーム描く(Draw はいらない)
// - カメラは、シーンが持って登録したものを借りて、海を見る場所に置く(FollowCamera と同じ考え方)
class SeaStage {
public:
	/// <summary>
	/// 最初に1回だけ: 海・空・太陽・船を置き、カメラを水面の近くに置く
	/// </summary>
	/// <param name="camera">動かすカメラ(持ち主ではない。シーンが持ち、CameraManager に登録したもの)</param>
	/// <param name="settings">場面ごとの置き方(カメラ・船・太陽の位置など)</param>
	void Initialize(Camera* camera, const SeaStageSettings& settings);

	// 毎フレーム: 船をゆらして前へ進め、水とカメラの値を GPU へ送る
	void Update(float deltaTime);

#ifdef USE_IMGUI
	// 確認用: カメラ・船・太陽の位置をいじる(良い値が見つかったら、GameConfig.h の場面ごとの kSettings に写す)
	void DrawImGui();
#endif

private:
	Camera* camera_ = nullptr;   // 借りているカメラ

	Water water_;           // 海面
	Skysphere skysphere_;   // 空

	// 船は Player と同じく、親子に分ける
	// - boatRoot_: モデルなし。位置と向き(Y の回転)だけ
	// - boat_:     船のモデル。boatRoot_ の子で、ゆれ(上下・傾き)と大きさを持つ
	// - cannon_:   大砲のモデル。boat_ の子なので、船と一緒にゆれて、一緒に大きくなる
	// - 分ける理由: エンジンの回転は X → Y → Z の順に、ワールドの軸で回る
	//   - 1つの Object3D で向き(Y)と傾き(X, Z)を持つと、船の軸ではなく、ワールドの軸で傾いてしまう
	//   - 子にすれば、傾きは、親(船の向き)から見た軸で回る
	Object3D boatRoot_;
	Object3D boat_;
	Object3D cannon_;

	Object3D sun_;   // 太陽

	float boatSailSpeed_ = 0.0f;   // 船が前へ進む速さ(Initialize で受け取る。0 = 進まない)
	float boatPitch_ = 0.0f;       // 船の前後の傾き(Initialize で受け取る。ゆれは、この角度を真ん中にする)
	float boatSinkDepth_ = 0.0f;   // 船を沈める深さ(Initialize で受け取る。上下のゆれは、この深さを真ん中にする)

	float time_ = 0.0f;   // 経過秒(船のゆれの sin に渡す)
};

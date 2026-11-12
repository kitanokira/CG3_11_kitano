#include "PlanarReflection.h"
#include "Render/Layer.h"
#include "Render/RenderSystem.h"

PlanarReflection::~PlanarReflection() {
	RenderSystem::UnregisterReflection(this);   // static。RenderSystem が先に消えていたら、何もしない
}

void PlanarReflection::Initialize(uint32_t width, uint32_t height) {
	if (isInitialized_) {
		return;   // 2回呼ばれても、名簿に2回載らないようにする
	}
	renderTexture_.Initialize(width, height, { 0.0f, 0.0f, 0.0f, 1.0f });
	camera_.Initialize();
	camera_.HideLayer(Layer::Water);       // 水そのものは、反射に描かない(下から見ると、水が邪魔をするため)
	camera_.HideLayer(Layer::DebugLine);   // デバッグ線も、反射には描かない
	RenderSystem::GetInstance()->RegisterReflection(this);
	isInitialized_ = true;
}

void PlanarReflection::SetPlane(const Vector3& point, const Vector3& normal) {
	planePoint_ = point;
	planeNormal_ = Normalize(normal);   // 折り返しの式は、法線の長さが1のときだけ正しい
}

bool PlanarReflection::UpdateCamera(const Camera* source) {
	sourceCamera_ = nullptr;   // まず「今フレームは、まだ作っていない」にする(前のフレームのメモを消す)
	if (!isInitialized_ || !isEnabled || source == nullptr) {
		return false;
	}

	// 画面のカメラの「右・上・前・位置」を取り出す(ワールド行列の 1〜4 行目)
	const Matrix4x4& world = source->GetWorldMatrix();
	const Vector3 right = { world.m[0][0], world.m[0][1], world.m[0][2] };
	const Vector3 up = { world.m[1][0], world.m[1][1], world.m[1][2] };
	const Vector3 front = { world.m[2][0], world.m[2][1], world.m[2][2] };
	const Vector3 position = { world.m[3][0], world.m[3][1], world.m[3][2] };

	// 平面の「表側」から、何メートル離れているか(マイナスなら、平面の裏側 = 水の中)
	// 平面にごく近い(clipPlaneOffset_ 以内)ときも、作らない(折り返したカメラが、傾けた近クリップ面の手前に入ってしまうため)
	const float d = Dot(planeNormal_, planePoint_);
	if (Dot(planeNormal_, position) - d <= clipPlaneOffset_) {
		return false;
	}

	// 点と向きを、平面で折り返す(向きは、平面の位置 d に関係しない)
	auto mirrorPoint = [&](const Vector3& p) {
		return p - planeNormal_ * (2.0f * (Dot(planeNormal_, p) - d));
	};
	auto mirrorVector = [&](const Vector3& v) {
		return v - planeNormal_ * (2.0f * Dot(planeNormal_, v));
	};

	// 折り返したカメラのワールド行列(上だけ符号を反転して、右手・左手の向きを保つ)
	// 反射カメラが映す絵は、上下が逆さまになるが、水のシェーダーが「写っている位置」で読むので、結果には影響しない
	const Vector3 mirroredPosition = mirrorPoint(position);
	const Vector3 rows[4] = { mirrorVector(right), -mirrorVector(up), mirrorVector(front), mirroredPosition };
	Matrix4x4 mirroredWorld = {};
	for (int i = 0; i < 4; ++i) {
		mirroredWorld.m[i][0] = rows[i].x;
		mirroredWorld.m[i][1] = rows[i].y;
		mirroredWorld.m[i][2] = rows[i].z;
		mirroredWorld.m[i][3] = (i == 3) ? 1.0f : 0.0f;
	}

	// 画角・縦横比・近い/遠い距離は、画面のカメラと同じにする
	// (縦横比は、反射の画像のものではなく、画面のカメラのもの。画面と同じ範囲を写すため)
	camera_.fovY_ = source->fovY_;
	camera_.aspectRatio_ = source->aspectRatio_;
	camera_.nearZ_ = source->nearZ_;
	camera_.farZ_ = source->farZ_;

	// 近クリップ面を、平面(より、clipPlaneOffset_ だけ奥)に合わせて傾ける: 平面より下(水の中)の物は、描かれない
	// 反射カメラは、平面の下にいるので、「(法線, -d')」の表側(= 平面より上)だけが残る
	camera_.SetObliqueClipPlane({ planeNormal_.x, planeNormal_.y, planeNormal_.z, -(d - clipPlaneOffset_) });
	camera_.SetWorldMatrix(mirroredWorld);
	camera_.transform_.translate = mirroredPosition;   // PS用のカメラ位置(DebugCamera と同じやり方)
	camera_.TransferMatrix();

	sourceCamera_ = source;   // 「このカメラ用に作った」と覚える
	return true;
}

#include "ScorePopupManager.h"
#include "Base/WinApp.h"
#include <algorithm>
#include <cmath>

void ScorePopupManager::Initialize(uint32_t numbersTexture, uint32_t plusTexture) {
	for (auto& popup : popups_) {
		popup.isActive = false;

		// 数字: 4桁(9999点まで)。左端を基準に置く(「＋」の右に並べるため)
		popup.number.Initialize(numbersTexture, 4);
		popup.number.SetAlign(NumberDisplay::Align::kLeft);
		popup.number.SetDigitSize(kDigitSize);

		// 「＋」: 画像の中心を基準にする
		popup.plus.reset(Sprite::Create(plusTexture, { 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f }));
	}
}

void ScorePopupManager::Spawn(const Vector3& worldPosition, int score, const Camera& camera) {
	for (auto& popup : popups_) {
		// 空いている枠を探す(使用中のものは飛ばす)
		if (popup.isActive) {
			continue;
		}

		// 3D → 画面の座標へ変換する
		//   ・受けた位置より、少し上にずらす
		//   ・ビュー射影行列を掛けると、画面の中が -1 ~ 1 になる(x: 左が -1、y: 上が +1)
		//   ・それを、画面のピクセルに直す(y は、画面では下向きが + なので、符号を反転する)
		const Vector3 position = { worldPosition.x, worldPosition.y + kWorldOffsetY, worldPosition.z };
		const Vector3 ndc = VectorTransform(position, camera.GetViewProjectionMatrix());
		const float screenWidth = static_cast<float>(WinApp::GetInstance()->GetClientWidth());
		const float screenHeight = static_cast<float>(WinApp::GetInstance()->GetClientHeight());
		popup.startPosition = {
			(ndc.x * 0.5f + 0.5f) * screenWidth,
			(-ndc.y * 0.5f + 0.5f) * screenHeight,
		};

		// 表示する点と、時間をセットして、使用中にする
		popup.number.SetValue(score);
		popup.timer.Start(kLifeTime);
		popup.isActive = true;
		return;
	}
}

void ScorePopupManager::Update(float deltaTime) {
	for (auto& popup : popups_) {
		if (!popup.isActive) {
			continue;
		}
		// 寿命が尽きたら、空きに戻す
		popup.timer.Update(deltaTime);
		if (popup.timer.IsFinished()) {
			popup.isActive = false;
		}
	}
}

void ScorePopupManager::Draw() {
	for (auto& popup : popups_) {
		if (!popup.isActive) {
			continue;
		}

		const float progress = popup.timer.GetProgress();   // 0.0 ~ 1.0

		// 上へ動く: 最初は速く、だんだんゆっくり(イーズアウト)
		const float rise = 1.0f - (1.0f - progress) * (1.0f - progress);
		const Vector2 center = { popup.startPosition.x, popup.startPosition.y - kRiseDistance * rise };

		// 出た直後だけ、大きく出て、すぐ元の大きさに戻る(ぽん、と出る)
		float scale = 1.0f;
		if (progress < kPopEnd) {
			scale += kPopScale * (1.0f - progress / kPopEnd);
		}

		// 透明度: 最初は、はっきり見せて、kFadeStart を過ぎてから、だんだん透明にする
		float alpha = 1.0f;
		if (progress > kFadeStart) {
			alpha = 1.0f - (progress - kFadeStart) / (1.0f - kFadeStart);
		}
		const Vector4 color = { 1.0f, 0.9f, 0.3f, alpha };   // 黄色(白い画像に色を掛けている)

		// 並べ方: 「＋」と数字を、ひとまとめにして、center を中心に置く
		popup.number.SetScale(scale);
		const float digitHeight = kDigitSize * scale;
		const float plusWidth = digitHeight;                  // 「＋」は正方形。高さと同じ幅にする
		const float totalWidth = plusWidth + popup.number.GetTotalWidth();
		const float left = center.x - totalWidth * 0.5f;

		// 「＋」
		popup.plus->SetSize({ plusWidth, digitHeight });
		popup.plus->SetPosition({ left + plusWidth * 0.5f, center.y });
		popup.plus->SetColor(color);
		popup.plus->Draw();

		// 数字(「＋」の右から始める)
		popup.number.SetPosition({ left + plusWidth, center.y });
		popup.number.SetColor(color);
		popup.number.Draw();
	}
}

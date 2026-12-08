#pragma once
#include"Math/Vector.h"
#include <cstddef> 
#include <numbers>
#include <cstdint>

// ボス(巨大なサメ)の調整用の値
namespace BossConfig 
{
	//全体
	inline constexpr float kMaxHp = 40.0f; //Hp
	inline constexpr float kScale = 4.0f;  //  魚のモデルを、何倍にして使うか(サメのモデルができるまでの仮)
	inline constexpr float kRadius = 3.0f; //ボスの当たり判定
	inline constexpr int kContactDamage = 2;  //プレイヤーに触れたときのダメージ
	inline constexpr int kAppearKillCount = 10;//通常の敵何体倒したら、出現するか
	inline constexpr float kAppearDistance = 28.0f; //プレイヤーから、どれだけ離れたところにだすか

	//色
	inline constexpr Vector4 kBodyColor = { 0.45f, 0.55f, 0.65f, 1.0f };   // ふだんの色(サメらしい青灰色)
	inline constexpr Vector4 kWarningColor = { 1.0f, 0.3f, 0.3f, 1.0f };   // 攻撃の構え〜攻撃中の色(赤)
	inline constexpr Vector4 kIndicatorColor = { 1.0f, 0.2f, 0.2f, 0.35f };//攻撃が来る範囲を表示する色

	// 爆発が当たったときのフラッシュ(体が一瞬だけ白く光って、「当たった」が分かる)
	inline constexpr Vector4 kHitFlashColor = { 1.0f, 1.0f, 1.0f, 1.0f };   // 光る色(白。α は 1 のまま = 不透明)
	inline constexpr float kHitFlashTime = 0.12f;                            // 光っている秒

	// ── 追いかける(BossStateChase) ──
	namespace Chase {
		inline constexpr float kSpeed = 2.0f;   // プレイヤーへ近づく速さ
		inline constexpr float kTime = 3.0f;    // 追いかける時間(これが過ぎると、攻撃に移る)
	}

	// ── 突進(BossStateCharge) ──
	namespace Charge {
		inline constexpr float kWindupTime = 0.8f;    // 構え(止まって赤く光る時間。この間に、よけてもらう)
		inline constexpr float kSpeed = 18.0f;        // 突進の速さ
		inline constexpr float kDashTime = 0.8f;      // 突進する時間(速さ × 時間 = 突進の距離)
		inline constexpr float kRecoverTime = 1.0f;   // 突進のあとの隙(止まっている時間)
	}

	//水しぶき
	namespace Splash {
		inline constexpr float kWindupTime = 0.6f;    //構え
		inline constexpr int kVolleyCount = 3;        //何回撃つか
		inline constexpr float kVolleyInterval = 1.0f;//撃つ間隔
		inline constexpr int kShotCount = 5;        //１回に撃つ数(扇形)
		inline constexpr float kShotAngleGap = 15.0f * std::numbers::pi_v<float> / 180.0f; //隣の弾との角度
		inline constexpr float kAimLockTime = 0.25f;      // 撃つ何秒前から、狙いを止めるか
		inline constexpr float kRecoverTime = 1.0f;      // 撃ち終わったあとの隙

		// 水の弾(WaterProjectile)
		inline constexpr float   kShotSpeed = 10.0f;      // 速さ
		inline constexpr float   kShotLifeTime = 2.5f;    // 何秒で消えるか(速さ × 時間 = 射程)
		inline constexpr float   kShotRadius = 0.5f;      // 見た目と当たり判定の半径
		inline constexpr int     kShotDamage = 1;         // プレイヤーに当たったときのダメージ
		inline constexpr Vector4 kShotColor = { 0.4f, 0.7f, 1.0f, 1.0f };   // 色(明るい水色)
		inline constexpr size_t  kShotPoolSize = 24;      // 同時に出せる数(5発 × 3回 = 15発に、余裕を足した)
	}

	namespace Explosion {
		inline constexpr const char* kParticleGroup = "BossExplosion";  // グループの名前
		inline constexpr const char* kTexture = "2D/circle.png";        // 粒の画像(エンジンの Resources)
		inline constexpr uint32_t kMaxParticles = 512;                  // 同時にいられる粒の数
		inline constexpr uint32_t kParticleCount = 200;                 // 1回の爆発で出す粒の数
		// 爆発の音(専用の音がないので、泡が割れる音を、低く・ゆっくり鳴らして、重い音にする)
		// - 0.5 = 1オクターブ低く、長さは2倍(約 0.57 秒 → 約 1.1 秒)
		inline constexpr float kSoundPitch = 0.5f;

		inline constexpr Vector3 kSpawnRange = { 3.0f, 1.0f, 3.0f };    // 出る位置のずれ(±。ボスの体くらい)
		inline constexpr float kRadialSpeedMin = 6.0f;                  // 横へ飛び散る速さ(m/s)
		inline constexpr float kRadialSpeedMax = 18.0f;
		inline constexpr float kUpSpeedMin = 4.0f;                      // 上へ跳ねる速さ(m/s)
		inline constexpr float kUpSpeedMax = 14.0f;
		inline constexpr float kGravity = -20.0f;                       // 重力(毎秒、速さに足す)
		inline constexpr float kLifeTimeMin = 0.8f;                     // 寿命(秒)
		inline constexpr float kLifeTimeMax = 1.6f;
		inline constexpr float kStartSize = 1.5f;                       // 生まれたときの大きさ
		inline constexpr float kEndSize = 0.2f;                         // 消えるときの大きさ
		inline constexpr Vector4 kStartColor = { 1.0f, 0.65f, 0.2f, 1.0f };  // 橙
		inline constexpr Vector4 kEndColor = { 1.0f, 0.15f, 0.05f, 0.0f };   // 赤で透明
	}
}
# AL4_Game2「BUBBLE BUSTER」

このファイルには、AL4_Game2 だけのことを書く。エンジン全体の設計・方針は、リポジトリのルートの `CLAUDE.md` にある。
(Claude Code は、このフォルダのファイルを扱うときに、このファイルも自動で読む)

## 概要

- 見下ろし型のシューティング(XZ 平面)。泡弾で魚を閉じ込め、針で泡を割ると爆発し、近くの泡に連鎖する。ボス(巨大なサメ)を倒すとクリア。
- ブランチは `AL4/Game2/master` と、そこから切った `AL4/Game2/<番号>`。master には入れない。
- 入口は `AL4Game2`、シーンは `Scene/`、`SceneFactory` はこのフォルダの直下。最初のシーンは `GAMEPLAY`。

## 役割分担

- `GamePlayScene` は、当たり判定(`CheckCollisions`)とデータの受け渡しだけ。爆発や連鎖などの処理は、シーンに書かない。
  - `BubbleManager`: 泡と爆発の演出を持ち、連鎖を計算する(`Pop` が、起きた爆発の一覧を返す)
  - `EnemyManager`: 通常敵の出現と、爆発のダメージ(`ApplyExplosion`)
  - シーンは、爆発を1つずつ、`EnemyManager` とボスに渡す
- `Player` は「今撃つか」だけを答える(`TryFireBubble` / `TryFireNeedle`)。弾を出すのはシーン。
- 敵・弾・泡・爆発の演出は、`Util/ObjectPool<T>` で使い回す。全部 `Initialize` で作り、`IsActive()` で空きを探す。ゲーム中は作ったり壊したりしないので、`Bubble` が持つ `Enemy*` が無効になることはない。

## ボス

- Stateパターン(`Enemy/BossState/`)。1つの攻撃 = 1つの状態クラスで、攻撃の中の段階(構え → 攻撃 → 隙)は、クラスの中の `Phase` で進める。
- `Boss::ChangeState` は予約だけで、切り替えは次の `Boss::Update` の最初に行う(`SceneManager::ChangeScene` と同じ考え方)。
- 攻撃の順番: `BossStateChase` は「次に使う攻撃」を受け取って作られ、攻撃を終えた状態が、次の攻撃を決めて渡す(今は、突進と水しぶきを交互に使う)。噛みつきは TODO(`BossStateChase.cpp`)。
- 水しぶきの水の弾は、プレイヤーの弾と同じく、シーンのプールにある。状態は `Boss::RequestShot` で頼むだけで、`GamePlayScene::SpawnBossShots` が、ボスの Update のすぐあとに撃って、頼みごとを空にする。

## 調整用の値

- `GameConfig.h`(種類ごとの namespace。例: `EnemyConfig::kMaxHp`)。ボスの値だけは `Enemy/BossConfig.h`(攻撃ごとの namespace。例: `BossConfig::Charge::kSpeed`)。

## 当たり判定・入力・include

- 当たり判定は、全部、高さを 0 にそろえた `Collision::Sphere`(`GameUtil::MakeCollider`)。
- エンジンにはマウスの位置がないので、`Util/MouseAim` が Win32 からカーソルを読み、y = 0 の面へレイを飛ばす。
- フォルダをまたぐ include は、相対パスで書く(`"../GameConfig.h"`)。

## モデル・アセット

- モデルは `AL4_Game2/Asset/Model/<名前>/` にある(`GetAssetPath`。作業フォルダからの相対パス)。
  - `name.obj` は三角面化したもので、ゲームが読むのはこちら(エンジンの OBJ ローダーは三角形しか読めず、`mtllib` と `usemtl` が必要)。
  - `name_quad.obj` は、Blender で直すための元データ(前 = -Z、上 = +Y)。
- このアプリの `PostBuildEvent` が、`Asset/` を exe の隣に `AL4_Game2/Asset/` としてコピーする。提出するときは、exe と一緒に `AL4_Game2/Asset/` も渡す。

## まだ仮のもの

- ボスは魚を大きくしたもの、針は泡の球を細長くしたもの、HUD は ImGui の窓(Release では何も出ない)。

# AL4_Game2「BUBBLE BUSTER」

このファイルには、AL4_Game2 だけのことを書く。エンジン全体の設計・方針は、リポジトリのルートの `CLAUDE.md` にある。
(Claude Code は、このフォルダのファイルを扱うときに、このファイルも自動で読む)

## 概要

- 見下ろし型のシューティング(XZ 平面)。泡弾で魚を閉じ込め、針で泡を割ると爆発し、近くの泡に連鎖する。ボス(巨大なサメ)を倒すとクリア。
- ブランチは `AL4/Game2/master` と、そこから切った `AL4/Game2/<番号>`。master には入れない。
- 入口は `AL4Game2`、シーンは `Scene/`、`SceneFactory` はこのフォルダの直下。シーンの流れは `TITLE` → `GAMEPLAY` → `RESULT` → `TITLE`(最初は `TITLE`)。
- 勝ち負けは、`GamePlayScene` が `Scene/GameResult.h` の `ResultData::lastResult` に置いてから `RESULT` へ切り替え、`ResultScene` が `Initialize` で読む(`ChangeScene` は名前しか渡せず、前のシーンは切り替えで壊れるため)。
- 海の背景(海・空・太陽・船)は `Stage/SeaStage` で、タイトルとリザルトが共用する(置き方と空の画像だけ `Stage/StageConfig.h` の `kSettings` で変える。ゲームオーバーは夕焼けの空)。リザルトの演出は、結果ごとのクラス(`ResultStage` を継承した `ClearStage` と `GameOverStage`)に分け、`ResultScene` は `Initialize` で結果を見て1つ作るだけ(結果で分けるのはそこ1か所)。場面だけの物は、`SeaStage` にフラグで足さず、その場面のクラスに持たせる。
- 何も描かないシーンでも、カメラを1台登録する(ないと `RenderSystem` が assert で止まる)。

## 役割分担

- `GamePlayScene` は、当たり判定(`CheckCollisions`)とデータの受け渡しだけ。爆発や連鎖などの処理は、シーンに書かない。
  - `BubbleManager`: 泡と爆発の演出を持ち、連鎖を計算する(`Pop` が、起きた爆発の一覧を返す)
  - `EnemyManager`: 通常敵の出現と、爆発のダメージ(`ApplyExplosion`)
  - シーンは、爆発を1つずつ、`EnemyManager` とボスに渡す
  - `BubbleManager` は、割れた泡ごとに水しぶきのパーティクル(`BubbleConfig::Splash`)も出す。グループは `Initialize` で作り、`Finalize`(シーンの `Finalize` から)で消す
  - 連鎖数は、シーンが `PopBubble` の最後に `PlayHud::ShowChain` へ渡すだけ。出し方は `UI/ChainPopup`(2連鎖以上で弾んで出て消える。値は `UiConfig::kChain〜`)。数字を並べる処理は `UI/DigitText` にまとめ、目標数と共用する
- `Player` は「今撃つか」だけを答える(`TryFireBubble` / `TryFireNeedle`)。弾を出すのはシーン。
- 敵・弾・泡・爆発の演出は、`Util/ObjectPool<T>` で使い回す。全部 `Initialize` で作り、`IsActive()` で空きを探す。ゲーム中は作ったり壊したりしないので、`Bubble` が持つ `Enemy*` が無効になることはない。

## ボス

- Stateパターン(`Enemy/BossState/`)。1つの攻撃 = 1つの状態クラスで、攻撃の中の段階(構え → 攻撃 → 隙)は、クラスの中の `Phase` で進める。
- 体の色: 状態クラスの `Boss::SetColor` は「光っていないときの色」を覚えるだけで、`TakeDamage` のフラッシュ(`kHitFlashTime` 秒だけ `kHitFlashColor`)が終わると、その色に戻る。Material の色を直接変えると、フラッシュとぶつかる。
- 終わりの演出中も `UpdateObjects` は動く。ゲームオーバーでは、シーンが `Boss::StopActing` を呼び、状態を捨ててその場で止める(攻撃と、構え・突進の音が続かないように)。
- `Boss::ChangeState` は予約だけで、切り替えは次の `Boss::Update` の最初に行う(`SceneManager::ChangeScene` と同じ考え方)。
- 攻撃の順番: `BossStateChase` は「次に使う攻撃」を受け取って作られ、攻撃を終えた状態が、次の攻撃を決めて渡す(今は、突進と水しぶきを交互に使う)。噛みつきは TODO(`BossStateChase.cpp`)。
- 水しぶきの水の弾は、プレイヤーの弾と同じく、シーンのプールにある。状態は `Boss::RequestShot` で頼むだけで、`GamePlayScene::SpawnBossShots` が、ボスの Update のすぐあとに撃って、頼みごとを空にする。
- 水しぶきは、構えと発射の間、次に撃つ弾の線を出す。撃つ `Splash::kAimLockTime` 秒前に向きを止め、撃つ瞬間には向き直さない(止まった線から逃げれば、よけられる)。線と弾は、`BossStateSplash.cpp` の同じ関数で位置と向きを決めるので、ずれない。

## 範囲の表示(予兆)

- `Util/RangeIndicator` が、攻撃や爆発の範囲を、水面のすぐ上に半透明の円・帯で出す。本番の画面でも出る、プレイヤー向けの表示(確認用の線 `DrawDebugColliders` とは別物)。
- その場で頼む形(エンジンの `LineDrawer` と同じ): `GamePlayScene::Update` の最初の `Reset` で前のフレームの表示を全部消し、出したいクラスがそのフレームの間に `DrawCircle` / `DrawLine` を呼ぶ。出し続けるときは毎フレーム呼ぶ。
- シーンが値で持ち、`Boss` と `BubbleManager` にポインタを渡す。中身は `Object3D` なので、シーンと一緒に消えるように、シングルトンにはしていない。
- 1フレームに出せる数には上限がある(`IndicatorConfig::kMaxCircles` / `kMaxLines`)。超えた分は、何も言わずに表示されない。
- 色の α が 1 より小さいと、エンジンが自動で半透明として描く。α が 1 の色(例: 体を光らせる `BossConfig::kWarningColor`)を渡すと、水面を隠す不透明な板になる。
- ボスの状態クラスは `Boss::ShowWarningLine` を通して頼み、形(位置・向き・長さ・幅)だけを決める。色は、ボスの攻撃で共通の `BossConfig::kIndicatorColor`。
- モデルは `Model/Circle`(半径1)と `Model/Square`(中心から端まで1)。どちらも上(+Y)向きの平らな板なので、拡大率がそのまま半径・半分の幅と長さになる。色はゲームで決めるので、`.mtl` は白。

## 調整用の値

- `GameConfig.h`(種類ごとの namespace。例: `EnemyConfig::kMaxHp`)。ボスの値は `Enemy/BossConfig.h`(攻撃ごとの namespace。例: `BossConfig::Charge::kSpeed`)、プレイヤーの値は `Player/PlayerConfig.h`(`PlayerConfig::`)、タイトル・リザルトの海の背景(`Stage/SeaStage`)の値は `Stage/StageConfig.h`(場面ごとの `XxxStageConfig::kSettings`)に分けてある。使う .cpp は、それぞれのファイルを include する。

## 当たり判定・入力・include

- 当たり判定は、全部、高さを 0 にそろえた `Collision::Sphere`(`GameUtil::MakeCollider`)。
- エンジンにはマウスの位置がないので、`Util/MouseAim` が Win32 からカーソルを読み、y = 0 の面へレイを飛ばす。
- フォルダをまたぐ include は、相対パスで書く(`"../GameConfig.h"`)。

## モデル・アセット

- 読み込みは `Util/GameAssets` の1か所にまとめる。`AL4Game2::Start` が最初のシーンを作る前に `LoadAll` を1回呼び、使う側は `GameAssets::GetModel(ModelId::Boat)` のように呼び名で取り出す(パスは書かない)。足すときは、enum と登録表に1行ずつ(書き忘れは `LoadAll` の assert が止める)。音も同じ形で `SoundId` に足す(`SoundManager::Load` は同じファイルでも毎回読み直すので、ここで1回だけ読む)。
- 音を鳴らすのは `Util/GameSound`(`PlayBGM` / `StopBGM` / `PlaySE`)。BGM は1曲だけで、各シーンの `Initialize` が `PlayBGM` で曲を頼む。同じ曲なら何もせず、別の曲なら前の曲を止めてから鳴らす(どの曲が鳴っているかは `GameSound` が覚えているので、シーンは止めなくてよい)。
- エンジンの `SoundManager::Play` は、同じ音がまだ鳴っている間は、ふつうは何もしない(多重再生の防止)。`GameSound::PlaySE` は最後の引数 `restart = true` で呼ぶので、SE は上書き(止めて最初から鳴らし直す)になり、連射しても毎回聞こえる。前の音を切らずに重ねたい音は、登録表の `copies` で何個か読み込むと、`GameSound::PlaySE` が順番に使う(今は泡が割れる音だけ 8 個)。
- SE は、その出来事を知っているクラスが鳴らす(被弾 = `Player::TakeDamage`、構え・突進 = `BossStateCharge` など)。シーンが鳴らすのは、弾を撃ったとき・泡弾がボスにはじかれたときのように、シーンで決まる出来事だけ。針の準備完了の音は、専用の音がないので、仮に決定の音を別に読み込んでいる。
- 連鎖は、計算とダメージを1フレームで済ませ、演出(爆発の球・水しぶき・割れる音)だけを `BubbleManager` が `BubbleConfig::ChainEffect::kInterval` 秒ずつ遅らせて出す(音は少しずつ高くなる)。泡と中の魚は、針が当たったフレームに全部消える。
- モデルは `AL4_Game2/Asset/Model/<名前>/` にある(`GetAssetPath`。作業フォルダからの相対パス)。
  - `name.obj` は三角面化したもので、ゲームが読むのはこちら(エンジンの OBJ ローダーは三角形しか読めず、`mtllib` と `usemtl` が必要)。
  - `name_quad.obj` は、Blender で直すための元データ(前 = -Z、上 = +Y)。
- このアプリの `PostBuildEvent` が、`Asset/` を exe の隣に `AL4_Game2/Asset/` としてコピーする。提出するときは、exe と一緒に `AL4_Game2/Asset/` も渡す。

## まだ仮のもの

- ボスは魚を大きくしたもの、針は泡の球を細長くしたもの、HUD は ImGui の窓(Release では何も出ない)。リザルトのロゴ `clear_logo.png` / `gameover_logo.png` は、スクリプトで作った文字だけの画像。

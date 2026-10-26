# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

A DirectX 12 mini-engine written as a school project (comments are in Japanese). Windows + Visual Studio only; there are no tests and no linter.

## Build / run

- Repository layout (since 2026-10-11): the Git root holds only `.git`, `.gitignore`, `.gitattributes` and this `CLAUDE.md`. Everything else lives in `project/` (the solution directory, `$(SolutionDir)`). Build output goes to `generated/` next to `project/` (git-ignored): `generated/outputs/<Configuration>/` (exe, lib, dlls, pdb; all projects share it) and `generated/obj/<ProjectName>/<Configuration>/` (intermediate files). Every path below is relative to `project/`.
- Solution: `CG_kitano.slnx` (toolset v145, x64 only, C++20, `/utf-8`). Configurations: `Debug` (`_DEBUG` + `USE_IMGUI`, compiler and linker warnings are errors), `Development` (`USE_IMGUI`, compiler warnings are errors, optimization is currently disabled except for `main.cpp` and `TestGame.cpp`), `Release` (no ImGui, warnings are not errors).
- CLI build (msbuild is not on PATH; use a VS Developer prompt; run it inside `project/`): `msbuild CG_kitano.slnx /p:Configuration=Debug /p:Platform=x64`
- Projects: `CG_kitano.vcxproj` (the app: `main.cpp` holds only `WinMain` and must stay within 30 lines for the course, the game entry class is `TestGame.h` / `TestGame.cpp` and the scene is `GamePlayScene.h` / `GamePlayScene.cpp`, all registered by hand in the vcxproj and filters; `TestGame.cpp` and `GamePlayScene.cpp` copy `main.cpp`'s Development-only `MaxSpeed` / `WholeProgramOptimization` override, whose reason is not recorded), `Engine/EngineLib.vcxproj` (static lib with all engine code, including our own `ImguiManager`), `Engine/Externals/DirectXTex` and `Engine/Externals/imgui/ImGui.vcxproj` (third-party static libs, grouped in the `externals` solution folder in the `.slnx`). The old `AL4_Game1` skeleton app was removed on 2026-10-11 (it is still in git history) and will be rebuilt on its own branch. EngineLib references DirectXTex and ImGui, and the static-lib dependency flows to the apps, so an app only needs a `ProjectReference` to `EngineLib` (verified in Debug / Development / Release). A new app must also import `Common.props` (include paths) and `#include <imgui/imgui.h>` itself if it calls ImGui.
- New engine files must be added by hand to `Engine/EngineLib.vcxproj` (explicit `ClCompile`/`ClInclude` lists) **and** to `Engine/EngineLib.vcxproj.filters` (the `Filter` name is the physical folder path, e.g. `3D\Model`; a new folder also needs its own `<Filter Include=...>` entry, parent folders included). The filters file only controls the Solution Explorer grouping (the build does not need it), but the course checks it. Adding files from the Visual Studio UI updates both files automatically; files added from the explorer, by script or by Claude do not. Close Visual Studio before editing either file.
- Run with the solution directory (`project/`) as the working directory: shaders are compiled at runtime by DXC from the relative paths `Engine/Shaders/*.hlsl` (they are `ExcludedFromBuild` in MSBuild). `Common.props` fixes the Visual Studio debugger working directory to `$(SolutionDir)` for apps, so F5 works even though the exe is in `generated/outputs/`; double-clicking a Debug / Development exe does not work (no `Engine/` next to it). Resource paths are relative (`GetEngineResourcePath` returns `Engine/Resources/...`), so a **Release** exe can be distributed: its post-build step copies `Engine/Shaders` and `Engine/Resources` next to the exe (`xcopy /D`, defined in `Common.props`). Zip `generated/outputs/Release/` as: exe + `dxcompiler.dll` + `dxil.dll` + `Engine/` (not `.lib` / `.pdb` / `logs` / `imgui.ini`). Game-specific resources (a per-app `Resources` folder) are not designed yet; decide when rebuilding AL4_Game1. The post-build step of every app configuration (defined in `Common.props`) copies `dxcompiler.dll` and `dxil.dll` next to the exe.
- `Common.props` holds all shared compiler / linker settings for our own code (`OutDir` / `IntDir` under `generated/`, include paths, defines per configuration, C++20, `/utf-8`, warning level and warnings-as-errors, `RuntimeLibrary`, the DXC dll copy for apps). The vcxproj files keep only what must come before `Microsoft.Cpp.props` (toolset, `ConfigurationType`, `CharacterSet`, `WholeProgramOptimization`), the file lists and the references. `GetEngineResourcePath("2D/uvChecker.png")` resolves to the relative path `Engine/Resources/2D/uvChecker.png` (relative to the working directory). To change a setting for every project, edit `Common.props`, not the vcxproj files.

## Architecture

- `Engine` (`Engine/Engine.h`) is a static facade (not instantiable). The engine owns the loop and the game plugs in (like Unity's `MonoBehaviour`, not a `Framework` base class that the game inherits): the app derives from `Game` (`Engine/Game.h` / `Game.cpp`: virtual `Start` / `Update` / `Draw`, plus `RequestEnd()` (protected) and `IsEndRequest()` (public) for the end flag; it also owns the current scene, see the Scenes bullet) and `main.cpp` calls `Engine::Run<TestGame>(L"CG2")`. `Run` does `Initialize` → `T game; game.Start();` → loop of `ProcessMessage() && !IsEndRequest()` / `BeginFrame` / `Update` / `Draw` / `EndFrame` → leaving the scope destroys `game` first → a `FinalizeGuard` calls `Finalize` (also on exceptions). The engine code never references the game class (dependency inversion). The facade also has texture loading, `DrawTriangle`/`DrawSphere` (no caller right now; `Triangle` draws one triangle) and the directional light; audio is not in `Engine` (see `SoundManager` below). The game entry class lives in `TestGame.h` / `TestGame.cpp` next to `main.cpp`: it only picks the first scene (`SetScene`) and handles the ESC key. If the course requires a `Framework` class that `Game` inherits (slides 10_04ex), a thin `Framework` wrapping `Engine::Run` is the planned shape, not a rewrite.
- Scenes (class-based, as in the course; Unity / Unreal treat scenes as data instead, and the long-term vision below is data-driven): `BaseScene` (`Engine/Scene/BaseScene.h`, engine side) has virtual `Initialize` / `Finalize` (empty by default) and pure virtual `Update` / `Draw` (so it is abstract). Concrete scenes such as `GamePlayScene` (`project/`) are app side and derive from it. `Game` owns the current scene as `std::unique_ptr<BaseScene>`: `SetScene` does old `Finalize` → release → new `Initialize` (call it only from `Start()`; calling it inside `Update` would destroy the running scene), `Game::Update` / `Draw` forward to the scene, and `~Game` calls `Finalize`. A `Game` subclass that overrides `Update` must call `Game::Update()` itself. `Game.h` includes `BaseScene.h` (not a forward declaration) because of the `unique_ptr<BaseScene>` member. Next chapter: a `SceneManager` (deferred switching, and `BaseScene` gets a `sceneManager_` pointer), so `Game.h` / `Game.cpp` will change a lot.
- Init order in `Engine::Initialize` matters: WinApp → DirectXCommon → SrvManager → TextureManager → Input → DXCManager → PipelineManager → LightManager → 1x1 white texture (no model may be created before this) → Triangle/Sphere/Sprite/LineDrawer → ModelBatcher → ParticleManager → Sound → ImGui. `Finalize` unwinds in reverse (ImGui first, so its SRV free callback can still reach SrvManager; then `SoundManager::Terminate()` while COM is still alive; the default Triangle/Sphere `unique_ptr`s are reset before DirectXCommon; SrvManager is terminated before DirectXCommon) and ends with `ReportLiveObjects()` (registered with `atexit`; whether the `atexit` indirection is still needed is unverified). The screen size (1280x720) is defined only in `WinApp`; `Engine::Initialize` hands it to `DirectXCommon::Initialize(hwnd, width, height)`, which owns it (swap chain, depth buffer, viewport, scissor) and exposes `GetWidth()` / `GetHeight()`; `Camera` (aspect ratio) and `Sprite` (projection) read it from there, so a `Camera` must be created after `Engine::Initialize`. Scene View (render to a texture of another size) will need a per-render-target size later.
- Most subsystems are singletons using `static std::unique_ptr sInstance_` with `GetInstance()` / `Terminate()`: WinApp, DirectXCommon, SrvManager, TextureManager, PipelineManager, LightManager, CameraManager, ParticleManager, LineDrawer, SoundManager. Add new ones the same way and call `Terminate()` from `Engine::Finalize`. Not everything has to be a singleton: `ImguiManager` is owned by `Engine` through a `std::unique_ptr` because only Engine touches it.
- The SRV heap (256 descriptors, `kMaxSRVCount`) is owned by `SrvManager` (`Engine/Graphics`, singleton). Everyone who needs an SRV (TextureManager, ParticleManager (one per particle group), ImGui) calls `SrvManager::Allocate()` for a free index (from 0) and never picks a number by hand, then `CreateSRVforTexture2D` / `CreateSRVforStructuredBuffer`. There is no Free yet (indices are never returned). `SrvManager::PreDraw()` sets the heap once per frame in `BeginFrame`. A texture handle is an index into `TextureManager::textures_` (separate from the SRV index), and `Load` caches by file path. `Engine::LoadTexture` submits the command list immediately and frees the upload buffers, so loading is synchronous.
- `PipelineManager` has three `PipelineKind`s (Object3D, Sprite, Primitive), each with one PSO per `BlendMode`. `Bind` skips redundant binds and `ResetBoundState()` runs every `BeginFrame`. Blend mode is set per kind (`SetBlendMode3D` / `SetBlendMode2D`); Primitive is fixed to None.
- Drawables: `ObjModel` (OBJ/MTL loaders, multiple meshes and materials, draws itself via `Draw`), `Sprite` (shared static VB/IB, dirty-flag matrix updates, `Sprite::Create`), `Triangle`/`Sphere` (drawn through `Engine::DrawTriangle`/`DrawSphere`, which bind the PSO and light first; the default instances are `unique_ptr`s in `Engine`), `SoundManager` (`Engine/Audio`, singleton; games use its short static functions `SoundManager::Load` / `Play` / `Stop` / `Pause` / `Resume`, which return / take a `uint32_t` handle, so load in a scene's `Initialize()` (or `Start()`) before using it), `LineDrawer` (debug lines, flushed in `EndFrame`), particles (`ParticleManager` + `ParticleEmitter`, below).
- Particles (`Engine/3D/Particle`): `ParticleManager` (singleton) holds named `ParticleGroup`s in an `unordered_map`; one group = one texture = its own particle list, instancing buffer (StructuredBuffer, `kMaxInstance` = 1024 per group) and SRV, and costs one `DrawInstanced` per group. Create groups with `CreateParticleGroup("name", texturePath)` (a duplicate name asserts) and place a `ParticleEmitter("name", transform, count, frequency)` in the game: its `Update(deltaTime)` (called from the game's `Update`) calls `ParticleManager::Emit` when the frequency elapses. The game does not update or draw particles: `Engine::EndFrame` calls `ParticleManager::Update(unscaled deltaTime)` and `Draw()` after `ModelBatcher::Flush` and before `SpriteBatcher::Flush`, using the active camera from `CameraManager`. `useBillboard_` and the `AccelerationField` (`useField_`) are manager-wide and affect every group. Group draw order is not defined (`unordered_map`). The old single-group `ParticleSystem` was removed.
- ImGui UI is wrapped in `#ifdef USE_IMGUI`. The vendor ImGui sources (v1.93.0; the legacy `ImGui_ImplDX12_Init` was removed, so init uses `ImGui_ImplDX12_InitInfo` with SRV alloc/free callbacks that go through `SrvManager`) live in `Engine/Externals/imgui` (do not edit). Our own `ImguiManager` (`Engine/ImGui`) always exists as a class: only its function bodies are inside `#ifdef USE_IMGUI` (empty without it), so `Engine` calls `Initialize` / `Begin` / `End` / `Draw` / `Finalize` without any `#ifdef`. `End()` = `ImGui::Render`, `Draw()` = issue the GPU commands, called in `EndFrame` before `DirectXCommon::PostDraw`; `DirectXCommon` does not know ImGui. The ImGui project is built with optimization disabled in Development (antivirus false-positive countermeasure); Release has no `USE_IMGUI`, so the exe contains no ImGui code even though `ImGui.lib` is still built and referenced.
- `Engine/Math` has its own `Vector`, `Matrix4x4`, `Transform`, `WorldTransform` (not DirectXMath). Cameras are in `Engine/Camera` (`Camera`, `DebugCamera`, `CameraManager`). A `Camera` owns its own constant buffer and is not part of `Object3D`; register each one with `CameraManager::GetInstance()->Register("name", &camera)` (the first one becomes active) and switch with `SetActiveCamera("name")` (the sample `GamePlayScene.cpp` toggles `main` / `debug` with Space). `ModelBatcher::Flush` and `LineDrawer::Draw` fetch the active camera themselves (there is no `SetCamera` any more), and `Camera`'s destructor unregisters it. `DebugCamera::Initialize()` must be called before registering its camera (its constant buffer is created there); `LightManager` is in `Engine/Light` (planned: user-created Directional / Point / Spot lights).
- Folder layout under `Engine/` (roles, not DirectX layers): `Base` (WinApp, Logger, StringUtility, TimeManager, ExceptionHandler, ComPtr.h), `Graphics` (DirectXCommon, DebugLayer, PipelineManager, SrvManager, TextureManager), `Camera`, `Light`, `2D` (Sprite, SpriteBatcher), `3D/Model` (ObjModel, loaders, ModelBatcher, Object3D, Object3DManager), `3D/Primitive` (Triangle, Sphere, LineDrawer), `3D/Particle` (ParticleManager, ParticleEmitter), `Audio`, `Input`, `Scene` (BaseScene), `Math`, `ImGui`, `Externals` (third-party: DirectXTex, imgui), plus `Resources` and `Shaders` (their relative paths are hardcoded in code). `Engine.h`, `Engine.cpp`, `Game.h`, `Game.cpp` stay at the `Engine/` root.
- Includes are rooted at `Engine/` (and `Engine/Externals` for third-party headers): write `#include "Math/Material.h"` or `<imgui/imgui.h>`, not `../../`. A header in the same folder may be included by bare name.
- Style: tabs, `trailingUnderscore_` members, Japanese comments. `.editorconfig` forces utf-8 and runs an en-US spell check on identifiers and comments (custom words go in `exclusion.dic`).

## Gotchas

- Rules in the root `.gitignore` that contain a `/` are anchored at the Git root, so source paths need the `project/` prefix (e.g. `/project/logs`, `!project/Engine/Externals/*/lib/`).
- `ImGui.vcxproj` and the DirectXTex vcxproj do not import `Common.props`, so they repeat the `OutDir` / `IntDir` lines themselves. A new third-party project must do the same, otherwise its output lands inside `project/`.
- Third-party libraries (planned: assimp, ImGuizmo) go in `Engine/Externals/<name>/{include,lib,bin}`. The end of `.gitignore` re-includes those `include` / `lib` / `bin` folders (the generic `[Bb]in/`, `[Dd]ebug/`, `x64/` rules would otherwise drop `.lib` / `.dll`), and `.gitattributes` marks `.lib` / `.dll` as binary. `.pdb` files are deliberately not tracked. After adding a library, check `git status` shows its `.lib` / `.dll`; if not, run `git check-ignore -v <file>`. GitHub rejects files over 100 MB (consider Git LFS or vcpkg for big libs).
- `.gitignore` has `[Dd]ebug/`: do not name a source folder `Debug` (that is why `DebugLayer` lives in `Engine/Graphics`).
- Include paths come from `Common.props` (`$(SolutionDir)`, `Engine`, `Engine\Externals`). Third-party projects (`ImGui.vcxproj`, DirectXTex) deliberately do not import `Common.props`: strict warnings (warnings as errors) must not apply to other people's code. Keep their `RuntimeLibrary` in line with EngineLib and the apps (Debug = MultiThreadedDebug, others = MultiThreaded).
- Visual Studio overwrites project files it has loaded with its in-memory copy. Close it before editing `.vcxproj` / `.slnx` / `.props` from a script, then reopen it.
- Branches are named `GE3_xx_yy`; PRs target `master`. The `CG2_LE2B.*` and `CG3_LE2A.*` folders at the root are IDE leftovers.

# Project Overview

このプロジェクトはC++ / DirectX 12で開発している自作ゲームエンジン。

Visual Studioを使用している。

UnityやUnrealEngine、KamataEngineを参考にして、
ゲームエンジンとして使いやすい構造を目指している。

## 参考にするエンジンの使い分け(最重要)

- 描画・処理の最適化 → UnrealEngine を参考にする
- エディタの操作性・UI・コンポーネント設計 → Unity を参考にする
- KamataEngine は、授業の基本実装・初心者向けの構造の参考にする

背景: Bunnyモデルは、30個描いた時点でFPSに揺らぎが出た(ほかのモデルは問題なし。原因は未調査)。
そのため、グラフィック機能に強いUnrealEngineを参考にして、3Dオブジェクトの描画処理を向上させていく。

# Engine Vision(目指す設計・長期)

エンジンは、Unityのように、Engine層とApp層に分け、ゲーム開発はApp層だけで行える状態を目指す。

- Engine層(EngineLib)とApp層(ゲーム側)を分ける
- GameObject + Component 方式(Unity風)
  - GameObjectはTransform(WorldTransform)を必ず持ち、MeshRenderer / SpriteRenderer / Camera / Light / Script などのComponentを組み合わせる
  - 「3DObject / 2DObject / Light / Camera / UI」は、継承ではなく、Componentの組み合わせを作るプリセット(Createメニュー)として用意する
- アセット管理: ModelManager / TextureManager / SoundManager が、パスをキーに読み込んで共有する。モデル(形のデータ)と、使う側(MeshRenderer: モデルへの参照 + Material)は分ける
- 描画: ゲーム側のコードは、直接描かず、描画システムに「描いてほしい」を登録する(Submit)。EndFrameで、Opaque → AlphaTest → Transparent → 2D の順に、まとめて描く。ModelBatcher / SpriteBatcher は、その前身
- 描画の最適化(UnrealEngine参考): インスタンシング・バッチ化・描画キュー(パス)から進める。静的バッチ(ImGuiのチェックで、初期配置以外は動かせなくする)も予定。効果は、まず計測で確認する
- Transformの更新(UnrealEngine参考・将来): 今は、`Object3DManager::UpdateTransforms()`が全Object3Dを「親 → 子」の順でまとめて更新する(`SubmitAll`が描く前に必ず呼ぶ。ゲームのUpdate中に親子のワールド座標を読みたいときは、手動で呼ぶ)。将来は、UnrealEngineの`USceneComponent`のように、値を変えた瞬間にワールド行列を更新して子へ伝え(Update中でも常に最新)、描画側へは印(dirty)を付けてフレーム終わりにまとめて送る方式にする。前提として、`translation_`などの公開メンバへの直接代入を、`SetTranslation()`のような窓口に変える必要がある(ImGuiからの編集との兼ね合いを先に決める)
- Editor(ImGui): Hierarchy / Inspector / Scene View(RenderTexture) / Project(ファイル一覧) / Console。ドラッグ&ドロップで、モデル・テクスチャ・サウンドを導入できるようにする
- Editor(ギズモ・将来): ImGuizmoを導入し、Release以外で、Object3D / SpriteのTransformを実行中にUnityのように編集できるようにする。順番は、Scene View(RenderTextureに3Dを描いてImGuiのウィンドウに貼る。ゲーム画面は小さなパネルになる) → Hierarchy → Inspector → ギズモ。エディタ部分は`#ifdef USE_IMGUI`の中に閉じ込める。親がいる物をギズモで動かすときは、結果を親の逆行列でローカルに直して`transform`に書き戻す
- Script: Componentを継承したC++クラス(Start / Update など)
- シーンの保存・読み込み(JSONなど)
- 進め方: 既存の設計を壊す大規模な変更はしない。小さな段階に分け、既存のDrawなどを残しながら移行する

# Development Rules

- 既存の設計を確認せず、大規模な構造変更をしない
- まず現在のコードを読んでから修正案を提示する
- .hと.cppを適切に分離する
- 変更した理由を初心者にも分かるように説明する
- 不明な部分を推測で断定しない
- 既存のクラスやシステムを尊重する
- UnityやUnrealEngine、KamataEngineとの比較説明は歓迎する
- コードを変更する前に、変更内容と変更するファイルを説明する
- コードを変更する前に、変更するファイルと変更内容(変更前後のイメージ)を提示し、ユーザーの許可を得てから変更する(許可なしに編集しない)
- 許可は変更ごとに毎回取る。過去の許可を別の変更に流用しない
- コードの変更が完了したら、変更したファイル・変更内容・確認結果を必ず通知する
- ユーザーが実装を依頼した場合でも、既存コードとの関係を確認してから変更する
- 設計上複数の方法がある場合は、まず選択肢とそれぞれのメリット・デメリットを説明する
- 学習目的のため、単に完成コードを提示するだけでなく、なぜその実装になるのかを説明する
- 既存のコードで理解が必要な部分がある場合は、そのコードを確認してから回答する
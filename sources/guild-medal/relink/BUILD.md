# 公会奖章·救世的猎人 / Savior’s Guild Crystal · 1.2.1

`guild-medal` · MHGU 1.4.0 · Relink Native ABI 17 (992 bytes) · Windows x64 / Android ARM64

## 中文

从 `relink/` 运行命令。先按 [RUNTIME.md](RUNTIME.md) 准备 SDK 和工具链。将 `$sdk` 指向包含 `runtime/mod_native.h` 的 SDK 根目录，`$run` 指向 `02_build/latest/runs/` 下带 `.mhgu-task` 文件的新目录。重新生成内部 ARM32 输入还需将 `arm-none-eabi-gcc` 加入 PATH。

安装 Python 的 `pyelftools`、`numpy` 和 `Pillow`。请自行准备以下本地输入。

- `04_assets/MHW_extract/wp/charm/charm081/mod/` 中的 `charm081.mod3` 及 `charm081_BM.tex`、`charm081_EM.tex`、`charm081_XM.tex`。
- `04_assets/MHGU_romfs/romfs/nativeNX/` 下的 `arc/weapon/w01/001.arc` 和 `arc/player/com/f/001/body.arc`，分别提供骨架和材质模板。
- `.tools/frontier-weapon-sdk/tools/package_release.py` 提供 `KINDS` 和 `write_arc`。`06_tools/appearance_studio/vendor/texwrite.py` 提供支持 RGBA8 的 `encode_tex`。本地编码器采用岛子乐的贴图排列经验，未随源码分发。
- `06_tools/check_relocations.py` 使用支持 NRO 和 `describe()` 的项目版本，基于 Lawrence-al 的 Forge PR #7。

把 `$run/mod/romfs/` 作为输入。该目录必须同时包含逻辑和 `nativeNX/arc/forge/guild_medal.arc`。只传 `--only plugin` 可单独编译逻辑，运行仍需同版 ARC。

## English

Run the commands from `relink/`. Follow [RUNTIME.md](RUNTIME.md) for the SDK and toolchains. Set `$sdk` to the SDK root containing `runtime/mod_native.h` and `$run` to a fresh directory under `02_build/latest/runs/` with a `.mhgu-task` file. Rebuilding the internal ARM32 input also requires `arm-none-eabi-gcc` on PATH.

Install `pyelftools`, `numpy` and `Pillow`. Supply these local inputs.

- `charm081.mod3`, `charm081_BM.tex`, `charm081_EM.tex` and `charm081_XM.tex` in `04_assets/MHW_extract/wp/charm/charm081/mod/`.
- The skeleton and material templates `arc/weapon/w01/001.arc` and `arc/player/com/f/001/body.arc` under `04_assets/MHGU_romfs/romfs/nativeNX/`.
- `.tools/frontier-weapon-sdk/tools/package_release.py` for `KINDS` and `write_arc`, plus `06_tools/appearance_studio/vendor/texwrite.py` for an RGBA8-capable `encode_tex`. The local encoder uses texture layout work by 岛子乐 and is excluded from this source tree.
- The project's NRO-aware `06_tools/check_relocations.py` with `describe()`, adapted from Lawrence-al's Forge PR #7.

Use `$run/mod/romfs/` with both the logic and `nativeNX/arc/forge/guild_medal.arc`. The optional `--only plugin` builds just the logic. The matching ARC is still required at runtime.

## 构建命令 / Build commands

1. 需要重建内部输入时执行以下命令。Run this step to regenerate the internal input.

```powershell
python -B -X utf8 01_plugins/guild_medal/build.py $run
```

2. 按 [RUNTIME.md](RUNTIME.md) 暂存私有输入和清单，选择 `guild_medal`。Stage the private input and manifest as described in [RUNTIME.md](RUNTIME.md), using `guild_medal`.

```powershell
python -B -X utf8 01_plugins/_shared/runtime_batch/build.py $run $sdk Windows Android guild_medal
```

两端输出位于 `$run/<platform>/runtime_mods/guild-medal/`。ARM32 中间文件只用于构建，请勿安装。公开源码未附私有输入，本次整理未重建完整成品或复测游戏。

Both targets write to `$run/<platform>/runtime_mods/guild-medal/`. The ARM32 intermediate is for build use only. Do not install it. Private inputs are excluded. The full release and in-game tests were not rerun for this source snapshot.

## Runtime 服务 / Runtime services

使用 ABI 17 的 Runtime 回调和游戏原生接口。构建时仅映射明确支持的导入，运行时不再查询 Forge 服务。存档接口使用相对路径 save_0/。Linux 构建需将 MinGW-w64 放入 PATH，并用 MHGU_ANDROID_CLANG 指向 NDK Clang。ARM 输入、工具链与游戏资源由构建者在本地准备。

The ABI 17 adapter binds an explicit list of imports to Runtime callbacks and game functions. It no longer queries Forge at runtime. Save paths are relative to save_0. For Linux builds put MinGW-w64 on PATH and set MHGU_ANDROID_CLANG to the NDK Clang executable. Supply the ARM inputs, toolchains and game resources locally.

Windows x64 在 Linux Wine 下用 15 个模块正反序进任务并正常退出。覆盖设置回读、菜单关联、显隐和结算减速。未覆盖全部玩法分支。Android ARM64 仅交叉编译。

Windows x64 ran under Wine with 15 modules in both orders. Tests covered quest entry, normal exit, settings reload, menu discovery, visibility and quest slowdown. Some gameplay branches remain untested. Android ARM64 was cross-compiled only.

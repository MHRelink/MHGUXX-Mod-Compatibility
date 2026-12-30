# 任务柜台批量完成 / Quest Batch Clear · 1.1.0

`quest-batch-clear` · MHGU 1.4.0 · Relink Native ABI 17 (992 bytes) · Windows x64 / Android ARM64

## 中文

从 `relink/` 运行命令。先按 [RUNTIME.md](RUNTIME.md) 准备 SDK 和工具链。将 `$sdk` 指向包含 `runtime/mod_native.h` 的 SDK 根目录，`$run` 指向 `02_build/latest/runs/` 下带 `.mhgu-task` 文件的新目录。重新生成内部 ARM32 输入还需将 `arm-none-eabi-gcc` 加入 PATH。

先用自己的原版 GU 1.4.0 RomFS 生成任务保护表。下方的 `$romfs` 指向包含 `nativeNX/` 的目录。生成器读取村庄公共脚本、NPC 条件、任务及委托数据，重新生成本地 `01_plugins/quest_batch_clear/progression.inc`。它只适用于原版任务目录。

请在本地提供 `06_tools/check_relocations.py`，使用支持 NRO 的项目版本（基于 Lawrence-al 的 Forge PR #7）。下面的第二条命令会运行这项检查。

把 `02_build/latest/quest_batch_clear/romfs/` 作为输入。未附任务表、存档或存档修复工具。游戏内测试请使用副本存档。

## English

Run the commands from `relink/`. Follow [RUNTIME.md](RUNTIME.md) for the SDK and toolchains. Set `$sdk` to the SDK root containing `runtime/mod_native.h` and `$run` to a fresh directory under `02_build/latest/runs/` with a `.mhgu-task` file. Rebuilding the internal ARM32 input also requires `arm-none-eabi-gcc` on PATH.

Generate the progression safeguards from your own stock GU 1.4.0 RomFS. Set `$romfs` to the directory containing `nativeNX/`. The generator reads village scripts, NPC conditions, quests and requests to regenerate the local `01_plugins/quest_batch_clear/progression.inc`. The table assumes the stock quest directory.

Supply the project's NRO-aware `06_tools/check_relocations.py` locally (adapted from Lawrence-al's Forge PR #7). The second command below runs that check.

Use `02_build/latest/quest_batch_clear/romfs/` as input. Quest data, save files and save repair utilities are excluded. Use a separate save copy for in-game testing.

## 构建命令 / Build commands

1. 需要重建内部输入时执行以下命令。Run this step to regenerate the internal input.

```powershell
python -B -X utf8 01_plugins/quest_batch_clear/make_progression.py $romfs
python -B -X utf8 01_plugins/quest_batch_clear/build.py
```

2. 按 [RUNTIME.md](RUNTIME.md) 暂存私有输入和清单，选择 `quest_batch_clear`。Stage the private input and manifest as described in [RUNTIME.md](RUNTIME.md), using `quest_batch_clear`.

```powershell
python -B -X utf8 01_plugins/_shared/runtime_batch/build.py $run $sdk Windows Android quest_batch_clear
```

两端输出位于 `$run/<platform>/runtime_mods/quest-batch-clear/`。ARM32 中间文件只用于构建，请勿安装。公开源码未附私有输入，本次整理未重建完整成品或复测游戏。

Both targets write to `$run/<platform>/runtime_mods/quest-batch-clear/`. The ARM32 intermediate is for build use only. Do not install it. Private inputs are excluded. The full release and in-game tests were not rerun for this source snapshot.

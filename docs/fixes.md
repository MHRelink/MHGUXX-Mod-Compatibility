# 三组兼容修复 / Three compatibility fixes

适用于 GU 1.4.0、Relink Runtime Mods。先核对版本。安装包、游戏资源和测试存档不在本库。生成器只向新目录写入，使用自己的已展开输入。不要在运行中的游戏目录内生成。正式环境请保留每个入口的启用顺序和个人配置。

| 组合 | 做法 | 验证范围 |
|---|---|---|
| 崛起太刀与黑伤·炽刃 | 将 rise-ls 3.7 升至团队的 3.8-Relink，黑伤使用 0.54.0。3.8 成品需另外取得。 | 旧版两序都失败。3.8 两序各测崛起、黑伤和原版，另测单装与登记采样，共 8 场正常退出。 |
| 曙光大锤 0.8.9 与 `frontier-five` 2.2.1 | 直接用 2.2.1 的独立动作库，保留曙光资源。勿套用 [1.2.0 旧补丁](../tools/hammer/USAGE.md)。 | 两边共用 W02 容器，登记的成员分离。2.2.1 的 30 招和 69 个私有动作槽可做本地检查。 |
| 蛮颚龙 1.1.0、司银龙 0.6.1 与秘传珠 0.9.28 | 从[三个独立 WASM 包](gu-levels-0.9.28.md)中选一个。复合珠使用 3501–3508，蛮颚龙保留 3180–3187，司银龙保留 23140–23145。 | Linux Relink/WAMR 用两组怪物素材登记测试两种顺序和三种宿主配置，18 组均通过。未加载完整怪物成品包。 |

**请用新角色离线测试秘传珠。** 旧档珠子不会自动换号。保留原包、完整存档及附加数据，不要来回切换。遇见注册失败或退出提示时请勿保存。大锤 0.8.9 重启后可能恢复默认关闭，请在道具箱重新选择曙光。

## 如何复核 / Reproduce

```sh
python tools/compat.py --mods rise-ls 4200-HS-Blade
python tools/compat.py --patched --mods rise-hammer frontier-five --all
python tools/compat.py --mods gu-levels anjanath-lab mhfz-em140
python tools/compat.py --patched --installed path/to/runtime_mods
```

[原包报告](../REPORT.md)和[补丁报告](../PATCHED.md)使用相同的珠子与素材登记。`gu-levels-shared` 表示检查共享道具表方案，`hammer-private` 表示检查独立锤动作库。没有安装目录时按登记检查。加上 `--installed` 后还会核对已启用包的清单、珠子 WASM、物品及配方表、资源内容和适用的大锤动作数据。检查不会修改游戏，也不会改写怪物素材编号。

- 太刀将两个独占虚表槽交还黑伤。崛起使用共享入口，只有同一猎人的风格查询经过下游时才接受旧标记。实测初始化 48 个 Hook 和 13 个补丁，进任务选崛起后有 60 个 Hook 和 13 个补丁。登记含延迟挂载。
- 2.2.1 的极之型大锤 51002 通过 `player\mot\fz19_hammer` 播放。增量包不接管 W02 公共动作库或 hitsize，容器交给 Relink 合并。同址入口照常列入复核。斩味接口使用完整有符号 32 位变化量，保留其他模块的正回复。1.2.0 曾有 58 个重叠槽，旧补丁对 25 招的双顺序实测只适用于当时的版本。
- 秘传珠单包提交 684 个物品。工房引用的另 29 项材料不重复登记。请用支持 1 MiB 内容批次的 Relink，停用其他珠子提供者。
- 太刀和旧版大锤的游戏测试在 Windows 隔离环境进行。[11 风格 2.2.1](../sources/frontier-five/验证记录.md) 与秘传珠点数制、独立司银龙 WASM 在 Wine 下按两种启用顺序运行，分别验证防具强化与太刀战斗。秘传珠和司银龙均先于武器包加载。Android 真机、完整第三方连段与联机尚未验证。

## English

Use GU 1.4.0 and Relink Runtime Mods. Bring your own expanded releases. This repository contains detection and build tools. It does not distribute game data, mod binaries or saves.

- Upgrade Rise LS to the team's separately supplied 3.8-Relink for HS Blade 0.54.0. Two exclusive virtual slots now belong to HS. Rise uses a shared callback and checks that its actor's query reached the downstream handler. Both orders passed with all three style choices on Windows 1.0-preview, including a stale Rise flag with HS active. Two additional control runs passed.
- Frontier 2.2.1 uses a private bank for 30 hammer moves and leaves both shared W02 entries to their owners. The [legacy hammer builder](../tools/hammer/USAGE.md) and its two-order gameplay results apply only to standard 1.2.0 with Rise Hammer 0.8.9. Reselect Rise at the item box if it resets after a restart.
- Install one [standalone gu-levels 0.9.28 variant](gu-levels-0.9.28.md) on a Relink host supporting 1 MiB batches. The module submits 684 items and references 29 additional materials. Jewels use 3501–3508, leaving 3180–3187 for Anjanath and 23140–23145 for Harudomerugu. Both registration orders passed with material fixtures on Linux. **Use a fresh offline character.** Back up all files and saves, including sidecars. Old jewel IDs are not migrated. Exit without saving on errors.

The [baseline](../REPORT.md) and [projection](../PATCHED.md) use the same item ownership. With `--installed`, `--patched` verifies the selected standalone jewel files and applicable private hammer data. Full monster packages, complete reward and save round trips, all attacks and damage, Android hardware and multiplayer remain untested.

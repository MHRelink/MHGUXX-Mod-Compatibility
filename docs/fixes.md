# 三组兼容修复 / Three compatibility fixes

适用于 GU 1.4.0、Relink Runtime Mods。先核对版本。安装包、游戏资源和测试存档不在本库。生成器只向新目录写入，使用自己的已展开输入。不要在运行中的游戏目录内生成。正式环境请保留每个入口的启用顺序和个人配置。

| 组合 | 做法 | 验证范围 |
|---|---|---|
| 崛起太刀与黑伤·炽刃 | 将 rise-ls 3.7 升至团队的 3.8-Relink，黑伤使用 0.54.0。3.8 成品需另外取得。 | 旧版两序都失败。3.8 两序各测崛起、黑伤和原版，另测单装与登记采样，共 8 场正常退出。 |
| 曙光大锤 0.8.9 与 `frontier-five` 2.0.0 | 直接用 2.0.0 的独立动作库，保留曙光资源。勿套用 [1.2.0 旧补丁](../tools/hammer/USAGE.md)。 | 两边共用 W02 容器，登记的成员分离。2.0.0 的 30 招和 69 个私有动作槽可做本地检查。 |
| 蛮颚龙 1.1.0 与秘传珠 0.9.28 独立点数制允许免素材版 | 按[道具补丁说明](../tools/relocate_gu_levels.py)生成增量包，在隔离目录合并，启用两款原包与三个配套目录模块。 | 两序均成功进入酒馆任务 12000100。8 个旧编号保留珠子，新编号 3510–3517 的售价与蛮颚龙素材一致。 |

**道具补丁请用新测试角色。** 未改原存档，不能区分旧存档中同号的珠子和素材。保留原包、完整存档及附加数据，不要来回切换。遇见注册失败或退出提示时请勿保存。大锤 0.8.9 重启后可能恢复默认关闭，请在道具箱重新选择曙光。

## 如何复核 / Reproduce

```sh
python tools/compat.py --mods rise-ls 4200-HS-Blade
python tools/compat.py --patched --mods rise-hammer frontier-five --all
python tools/compat.py --patched --installed path/to/runtime_mods
```

[原包报告](../REPORT.md)保留蛮颚龙与秘传珠的 2 条阻断。另列的司银龙 0.6.1 与秘传珠 0.9.28 仍须二选一。[补丁报告](../PATCHED.md)用相同规则重新扫描修改后的登记。两份报告均使用崛起太刀 3.8 与 `frontier-five` 2.0.0。没有安装目录时，`--patched` 模拟所选完整组合。在安装目录中还会检查具体文件，包括道具声明、已启用的三个目录模块、两套怪物清单、剥取与报酬、极之型动作路由和 W02 内的动作数据。`hammer-private` 表示核对内置分离方案，检查过程不写入游戏。三个目录模块计入 gu-levels 的 713 项登记，不额外计为三款玩法 MOD。版本、内容或启停不符会返回错误。

- 太刀将两个独占虚表槽交还黑伤。崛起使用共享入口，只有同一猎人的风格查询经过下游时才接受旧标记。实测初始化 48 个 Hook 和 13 个补丁，进任务选崛起后有 60 个 Hook 和 13 个补丁。登记含延迟挂载。
- 2.0.0 的极之型大锤 51002 通过 `player\mot\fz19_hammer` 播放。增量包不接管 W02 公共动作库或 hitsize，容器交给 Relink 合并。同址入口照常列入复核。1.2.0 曾有 58 个重叠槽，旧补丁对 25 招的双顺序实测只适用于当时的版本。
- 道具补丁将 684 个主要道具和 29 个工房素材分给三个 Runtime WASM 目录模块。秘传珠的两处服务探测改用已加载模块查询，原有道具行校验继续执行。无需 Forge 或独立 SDK。Monster-Ports 原包预留未改。历史测试曾将道具补丁与 1.2.0 锤补丁同装，7 个 Runtime 模块全部加载，成功进入蛮颚龙任务并退出。
- Windows 测试使用隔离存档、受控输入和实测动作数据。未验证全量混装、完整奖励和存档往返、所有连段与伤害、Android 真机或联机。

## English

Use GU 1.4.0 and Relink Runtime Mods. Bring your own expanded releases. This repository contains detection and build tools. It does not distribute game data, mod binaries or saves.

- Upgrade Rise LS to the team's separately supplied 3.8-Relink for HS Blade 0.54.0. Two exclusive virtual slots now belong to HS. Rise uses a shared callback and checks that its actor's query reached the downstream handler. Both orders passed with all three style choices on Windows 1.0-preview, including a stale Rise flag with HS active. Two additional control runs passed.
- Frontier 2.0.0 uses a private bank for 30 hammer moves and leaves both shared W02 entries to their owners. The [legacy hammer builder](../tools/hammer/USAGE.md) and its two-order gameplay results apply only to standard 1.2.0 with Rise Hammer 0.8.9. Reselect Rise at the item box if it resets after a restart.
- Follow the [item guide](../tools/relocate_gu_levels.py) for Anjanath 1.1.0 and standalone gu-levels 0.9.28 points edition with optional material waiver. **Use a fresh test character.** Keep all original files and matching saves, including sidecars. No automatic save migration is possible from item numbers alone. Exit without saving on errors. The three new Runtime catalog modules register 684 core items plus 29 workshop materials. No Forge or external SDK is needed. Both load orders reached Pub quest 12000100. A historical seven-module run combined the item overlay with the 1.2.0 hammer overlay.

The [baseline](../REPORT.md) and [projection](../PATCHED.md) both track Rise LS 3.8 and Frontier 2.0.0. The baseline has two blockers for Anjanath and gu-levels. Both reports separately list Harudomerugu 0.6.1 and gu-levels 0.9.28 as mutually exclusive. `--patched` projects the item overlay and checks the built-in hammer separation. With `--installed`, it also checks the provider modules, declarations, reward records, motion route and 69 private W02 clips. The three companion catalogs count under gu-levels. Neither report proves full compatibility. Complete reward and save round trips, full-roster gameplay, all attacks and damage, Android hardware and multiplayer remain untested.

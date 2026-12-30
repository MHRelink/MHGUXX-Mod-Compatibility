# 兼容修复 / Compatibility fixes

适用于 GU 1.4.0、Relink Runtime Mods。先核对版本。安装包、游戏资源和测试存档不在本库。生成器只向新目录写入，使用自己的已展开输入。不要在运行中的游戏目录内生成。正式环境请保留每个入口的启用顺序和个人配置。

| 组合 | 做法 | Windows 1.0-preview 结果 |
|---|---|---|
| 崛起太刀与黑伤·炽刃 | 将 rise-ls 3.7 升至团队的 3.8-Relink，黑伤使用 0.54.0。3.8 成品需另外取得。 | 旧版两序都失败。3.8 两序各测崛起、黑伤和原版，另测单装与登记采样，共 8 场正常退出。 |
| 曙光大锤 0.8.9 与极之型五武器 1.2.0 标准 W16/W17 | 按[锤补丁说明](../tools/hammer/USAGE.md)生成 frontier-five 的兼容副本，保留曙光资源。 | 58 个重叠槽已分开。两种顺序分别实测一套风格。X、A 攻击窗口与收刀正常。 |
| 蛮颚龙 1.1.0 与秘传珠 0.9.21 独立点数制允许免素材版 | 按[道具补丁说明](../tools/items/USAGE.md)生成增量包，在隔离目录合并，启用两款原包与三个配套目录模块。 | 两序均成功进入酒馆任务 12000100。8 个旧编号保留珠子，新编号 3510–3517 的售价与蛮颚龙素材一致。 |
| 秘传珠 3.2.0（dianshu-rm）与蛮颚龙 1.1.0 | 直接同开；`dianshu-rm` 检测到 `anjanath-lab` 后让出 `3180–3187`，只注册其余 256 个物品，无需改号或生成补丁。 | 测试专用占位模块验证：2 loaded / 0 failed，两个模块 `rc=0`，假人命中 93；真实蛮颚龙原包未在本库测试。 |

**道具补丁请用新测试角色。** 未改原存档，不能区分旧存档中同号的珠子和素材。保留原包、完整存档及附加数据，不要来回切换。遇见注册失败或退出提示时请勿保存。大锤 0.8.9 重启后可能恢复默认关闭，请在道具箱重新选择曙光。

**使用道具补丁时仍需停用 `dianshu-rm` 3.2.0**：该补丁启用的 `gu-levels` 与本模组硬冲突。`anjanath-lab` 单独与 `dianshu-rm` 3.2.0 同开由本模组的让位处理（见上表），不需要该道具补丁。

Keep `dianshu-rm` 3.2.0 disabled when using the item overlay, because the overlay enables `gu-levels`. `anjanath-lab` alone with `dianshu-rm` 3.2.0 is supported by the built-in yield: item IDs 3180–3187 are yielded and the other 256 items are registered.

## 如何复核 / Reproduce

```sh
python tools/compat.py --mods rise-ls 4200-HS-Blade
python tools/compat.py --patched --mods rise-hammer frontier-five --all
python tools/compat.py --patched --mods anjanath-lab dianshu-rm
python tools/compat.py --patched --installed path/to/runtime_mods
```

[原包报告](../REPORT.md)保留未应用两个补丁时的 3 条阻断。[补丁报告](../PATCHED.md)用相同规则重新扫描修改后的登记。两份报告均使用崛起太刀 3.8。没有安装目录时，`--patched` 模拟所选完整组合。在安装目录中还会检查具体文件，包括道具声明、已启用的三个目录模块、两套怪物清单、剥取与报酬、极之型动作路由和两份 W02 共享条目。锤资源默认位于同一数据根目录的 `mods/RiseHammer`。三个目录模块计入 gu-levels 的 713 项登记，不额外计为三款玩法 MOD。版本、内容或启停不符会返回错误。

- 太刀将两个独占虚表槽交还黑伤。崛起使用共享入口，只有同一猎人的风格查询经过下游时才接受旧标记。实测初始化 48 个 Hook 和 13 个补丁，进任务选崛起后有 60 个 Hook 和 13 个补丁。登记含延迟挂载。
- 锤保留双方 88 个原版动作。极之型 51002 的 25 条招式转到私有动作库，两个差分里的公共 W02 条目都由同一份曙光资源生成。共享 Hook 仍列入复核。
- 道具补丁将 684 个主要道具和 29 个工房素材分给三个 Runtime WASM 目录模块。秘传珠的两处服务探测改用已加载模块查询，原有道具行校验继续执行。无需 Forge 或独立 SDK。Monster-Ports 原包预留未改。两套补丁合装另测 7 个 Runtime 模块，全部加载，成功进入蛮颚龙任务并退出。
- `dianshu-rm` 3.2.0 在检测到 `anjanath-lab` 时由本模组自身过滤 `3180–3187` 并只提交其余 256 个物品；`--patched` 报告名为 `dianshu-yield`。测试使用只实现相同模组 ID/注册接口的占位模块；真实 `anjanath-lab 1.1.0` 原包未验证。
- Windows 测试使用隔离存档、受控输入和实测动作数据。未验证全量混装、完整奖励和存档往返、所有连段与伤害、Android 真机或联机。

## English

Use GU 1.4.0 and Relink Runtime Mods. Bring your own expanded releases. This repository contains detection and build tools. It does not distribute game data, mod binaries or saves.

- Upgrade Rise LS to the team's separately supplied 3.8-Relink for HS Blade 0.54.0. Two exclusive virtual slots now belong to HS. Rise uses a shared callback and checks that its actor's query reached the downstream handler. Both orders passed with all three style choices on Windows 1.0-preview, including a stale Rise flag with HS active. Two additional control runs passed.
- Follow the [hammer guide](../tools/hammer/USAGE.md) for Rise Hammer 0.8.9 and standard Frontier Five 1.2.0. A private motion bank separates 58 overlapping slots. Both load orders were tested, one style per order. Reselect Rise at the item box if it resets after a restart.
- Follow the [item guide](../tools/items/USAGE.md) for Anjanath 1.1.0 and standalone gu-levels 0.9.21 points edition with optional material waiver. **Use a fresh test character.** Keep all original files and matching saves, including sidecars. No automatic save migration is possible from item numbers alone. Exit without saving on errors. The three new Runtime catalog modules register 684 core items plus 29 workshop materials. No Forge or external SDK is needed. Both load orders reached Pub quest 12000100. A separate seven-module run combined both overlays successfully.
- `dianshu-rm` 3.2.0 yields item IDs 3180–3187 to `anjanath-lab` 1.1.0 and registers the other 256 items; `--patched` names this projection `dianshu-yield`. The evidence uses a placeholder module implementing the same module ID and registration interface, not the real Anjanath package. Do not enable `dianshu-rm` together with `gu-levels`.

The [baseline](../REPORT.md) and [projection](../PATCHED.md) both track Rise LS 3.8. The baseline warns about the two unpatched combinations. `--patched` projects the selected overlays. With `--installed`, it also checks the provider modules, declarations, reward records, motion route and matching shared W02 entries in the standard folder layout. The three companion catalogs count under gu-levels. Neither report proves full compatibility. Complete reward and save round trips, full-roster gameplay, all attacks and damage, Android hardware and multiplayer remain untested.

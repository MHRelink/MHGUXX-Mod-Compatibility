# 蛮颚龙与秘传珠兼容补丁 v1.0-Relink / Anjanath and gu-levels

只用于 GU 1.4.0，Windows x64 或 Android ARM64 Relink Runtime Mods。本补丁针对蛮颚龙 1.1.0 与秘传珠 12 独立版 0.9.21 点数制（允许免素材）。需要两个完整原包。请使用独立数据目录和新测试角色。旧编号 3180–3187 在原包中有两种含义，不能自动识别归属。**不要用已有进度直接试装或混用存档。**

1. 关闭游戏，单独备份整个存档目录（含角色附加数据）、两个原模块和配置。先在独立目录安装两款原版。已有 frontier-sdk、gu-song-tickets、secret-beads、旧 SDK、Forge 组件或其他道具整合包时请另建干净目录，不要覆盖。
2. 将补丁根目录合并到这个 Relink 数据根目录。确认 runtime_mods 下有 anjanath-lab、gu-levels 以及本补丁提供的 frontier-sdk、gu-song-tickets、secret-beads，五个都要启用。后三个是通过 Relink API 注册 508、35 和 170 条记录的 WASM 模块，无需 NRO。修改两项旧 SDK 文件探测，让秘传珠使用已加载的 Runtime 目录模块。保留道具行校验、配方、珠子与奖励逻辑。
3. 启动应见 `Frontier registry: split, 684 RM items` 和 `Secret beads ready: 170 recipes`。蛮颚龙素材改用 3510–3517。从酒馆接取任务 12000100。遇注册失败、道具表错误或物品异常，立即退出且不要保存。回退时恢复整套原模块和同一时点的存档，移出这三个新增目录。
4. Windows 1.0-preview 隔离环境验证了初始化、道具行、酒馆出发和任务内运行。完整报酬领取、存档往返、Android 实机和联机未验证。

## Build / 本地生成

用 Python 3.10+ 指向两个已展开的模块和一个不存在的输出目录。输出是增量补丁。仅供本机使用，保留原许可证。Use Python 3.10+ with the expanded modules and a new destination.

```sh
python tools/items/build.py path/to/anjanath-lab path/to/gu-levels new-overlay
```

## English

For GU 1.4.0 on Windows x64 and Android ARM64 Relink. Install both original releases in an isolated data directory first. Use Anjanath 1.1.0 and gu-levels 0.9.21 standalone points edition with the optional no-materials feature. **Use a fresh test character.** IDs 3180–3187 have different meanings in older saves. There is no automatic migration.

1. Close the game and back up the entire save folder including sidecars, both modules and settings. Use a clean folder without older catalogs, Forge, legacy SDK or other item packs.
2. Merge the overlay into that Relink data root. Enable anjanath-lab, gu-levels, frontier-sdk, gu-song-tickets and secret-beads together. The three catalog modules register 508, 35 and 170 items via the Runtime API. The two provider probes now query loaded modules. Item and recipe validation stays in place. No NRO is required.
3. Look for `Frontier registry: split, 684 RM items` and `Secret beads ready: 170 recipes`. Material IDs are 3510–3517. Start quest 12000100 at the Hunters’ Pub. On errors or unexpected inventory, exit without saving. To revert, remove the three new modules and restore both original folders and matching saves.
4. Windows 1.0-preview testing covered setup, item rows, Pub departure and quest activity. Full reward collection, save round trips, Android hardware and multiplayer remain untested.

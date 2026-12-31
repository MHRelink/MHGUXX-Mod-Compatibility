# 边境极之型（11 风格） 2.0.1

适用 MHGU 1.4.0。使用支持 Runtime Mods API 1、RUG1 和独立动作库的 Relink。运行 ID 为 `frontier-five`。

| 风格 ID | 保留内容 |
|---|---|
| 10–15 | 极之型大剑、双剑、太刀、斩斧、片手剑、铳枪 |
| 16、17 | 磁斩锤、穿龙棍及四件装备 |
| 51002、51003、51212 | 极之型大锤、长枪、狩猎笛 |

本版移除了旧版 19 风格中的速爆斧（爆速斧，18）和全部霸玉风格（50033–50039），以及它们的控制器、装备、图标、动作库和资源。**极之型斩斧 13 仍然保留。**

## 安装与回退

1. 退出游戏，先备份模组、配置、主存档及 Relink 扩展档。若角色还在用已移除的内容，请在旧版中换回原生装备与风格，另存一套完整备份。本包不会自动迁移旧档。
2. 将旧的 `runtime_mods/frontier-five` 整个移出加载目录，同时移出同 ID 的旧 RMOD。避免覆盖解压后残留旧资源。停用 `frontier-trio`、`frontier-twins`、`frontier-styles` 及重复提供相同内容的旧插件。
3. **单 WASM ZIP 和 RMOD 二选一。** 将玩家 ZIP 解压到 Relink 用户目录，确认只有一层 `runtime_mods/frontier-five/mod.ini`。也可以通过支持 RMOD 的管理器导入同版 RMOD。源码 ZIP 仅供复编。
4. 如同时使用秘传珠 0.9.28，三种独立包只选一份。使用支持 1 MiB 内容批次的宿主，保持 `gu-levels` 先于 `frontier-five` 加载。秘传珠另行提供。
5. 先用新角色离线测试。遇到登记失败、装备错位或物品异常，退出且不要保存。回退时移出新版，恢复同一时间点的旧包、配置和完整存档。

大锤和狩猎笛分别使用 `player/mot/fz19_hammer` 和 `player/mot/fz19_horn`。两者各自与其他模组共用 ARC 容器，需保留 Relink 的合并功能。不要再套用 1.2.0 锤补丁。

构建与测试见 [REBUILD.md](REBUILD.md) 和 [验证记录](验证记录.md)。源码中的 `footprint.json`、`hooks.csv` 与兼容库 `mods/frontier-five/` 的正式登记一致。原代码与文档采用 MIT 许可，Relink SDK 采用木兰宽松许可证 2.0。源码中保留原许可，交付目录另附两份许可。游戏资源的权利归各自权利人所有。

## Installation

Use Relink for GU 1.4.0 with RUG1 and private motion banks. This release keeps 11 styles, including Extreme Switch Axe, and removes Accel Axe and all seven Hagyoku styles. Back up the complete mod setup, main save and sidecars. Switch to native gear and styles in the previous version before upgrading. Move the entire old folder and any duplicate package out of the loader.

Install one player ZIP or RMOD. If using gu-levels 0.9.28, select one standalone variant and load it first. Use a fresh offline character. Old saves are not migrated automatically. Exit without saving if anything looks wrong. Restore the original packages and their matching backups together to roll back.

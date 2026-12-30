# 首批依据与边界 / Initial evidence and limits

2026-12-30，GU 1.4.0。本仓库汇总本地可复核的元数据，原始日志、游戏资源与保存数据均留在各自项目。每份 mod.json 的 evidence 说明各项来源。完整编号和位置见[当前报告](../REPORT.md)。

## 登记范围 / Scope

- 正式交付清单与普通、太刀专用入口去重，共 28 个自制 Runtime ID，包含停用的曙光大锤 0.8.9。崛起太刀按 3.8、崛起斩斧按 2.7.0 登记，资源路径对照现行构建脚本。显示版本以 mod.ini 为准。
- RM-API-MOD 的 9 项按内部 ID 识别。崛起大剑的目录名为 4.06，清单为 4.6.0。黑伤 AQ054 清单为 0.54.0。未从文件夹名推断版本或作者。各模块负责人可在 PR 认领。
- Monster-Ports 的六条自制物种记录链接到已有模块，另五条预留归入眠鸟、司银龙两个共享运行模块。只作为跨库对照，不算成五个新 MOD。地图、三组报酬号、任务和物种派生路径与[登记工具](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/main/tools/registry.py)一致。
- 未将测试探针、旧 Forge 合作版、同 ID 早期接口样例、单独配套资源、非本团队装机项或已转交的作品列为新的交付。曙光大锤 0.9、狩猎笛 rise-hh 和操虫棍 rise-ig 为在研候选，待正式交付再更新。

## 后续登记 / Additional registrations

- [#2](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/2) 增加 `fadongjineng-rm` 2.1.0。作者声明只读显示技能，未申报 Hook、写入或资源占用。The author reports a read-only skill HUD with no hook, write or resource claims.
- [#3](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/3) 增加 `dianshu-rm` 3.1.0。作者报告与 `gu-levels` 两种顺序均因道具 2991 重复而拒绝注册。与 `anjanath-lab` 的冲突依据为 3180–3187 号段重叠。两组互斥见[登记](../conflicts/exclusive.json)。归档内部差异尚未逐条列出。
- [#5](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/5) 的 `dianshu-rm` 3.2.0 在清单中声明与 `gu-levels` 互斥，作者用 `gu-levels` 0.9.17 占位模块验证加载器拦截。另一次 `anjanath-lab` 占位测试中，秘传珠让出物品号 3180–3187，仅注册其余 256 个物品。真实蛮颚龙 1.1.0 原包双向加载尚待验证。`dianshu-yield` 仅模拟物品让位，锻造配方仍完整检查。

The author of #3 reported duplicate item 2991 in both load orders with `gu-levels`. For [#5](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/5), the 3.2.0 loader exclusion was tested with a `gu-levels` 0.9.17 stub. A separate Anjanath stub test left 256 items registered by `dianshu-rm`. Both load orders with the original Anjanath 1.1.0 package remain unverified. The `dianshu-yield` projection retains all forge recipes. Archive member changes remain unverified. See the [pair registrations](../conflicts/exclusive.json).

## 证据来源 / Sources

| 来源 | 范围 |
|---|---|
| RM-API-20261229 | Windows Relink 3f0d1a5d。own、wide、outside、hsfirst 等实采表。优先使用被测模块成功注册的场次。未将旧版双刀、太刀、盾斧、斩斧的入口套给新版。 |
| 九模块设置 | Windows 1.0-preview。使用与现行版本匹配的注册记录。斩斧另取 2.7.0 的持武场次，补全 15 项注册。 |
| 曙光大锤 0.8.9 | 2026-12-30 单独隔离启动，Windows 1.0-preview，60 fps 设置。实采 18 个函数 Hook 和 7 个补丁。正常退出，未进任务。 |
| 现行源码与清单 | 任务合集按 1.3.0 的 7 个入口登记。怪物血条使用 HUD 接口。六只怪物关联 Monster-Ports，并对照 content.json 的物种和任务。 |
| 资源 | 只录入路径和已确认修改的内部条目。秘传珠的三份语言 ARC 已确认修改 Kitchen。未声明的 ARC 条目、裸内存改写、延迟挂载与配置分支仍需复核。 |

## 原包复现与历史证据 / Original releases

修复及实测范围见[兼容修复](fixes.md)。当前太刀已升级到 3.8，下述 3.7 为回归对照。

1. **蛮颚龙 1.1.0 与秘传珠 `gu-levels` 0.9.21**。两种顺序都在初始化报原版道具表不符，实得 3188 行。另有 3180 至 3187 的目录占用冲突。调整顺序不能修复，遇到退出提示不要保存。
2. **崛起太刀与黑伤**。Windows 1.0-preview 上太刀 3.7 与黑伤 0.54.0 两种顺序均复现。黑伤先装时太刀拒绝外部虚表，太刀先装时黑伤未安装战斗 Hook。两场均正常退出，加载摘要不能代表功能正常。
3. **曙光大锤与极之型五武器**。w02.arc 内 player/mot/w02/w02 被双方改写，依据为 ARC 差异及构建源码，原包未做实机同场判断。补丁后已在 Windows 复测。
4. **秘传珠与司银龙预留**。两种司银龙共享运行包并登记额外素材，原版表要求产生复核提示。没有该组合的初始化结论。

旧记录中若干大规模混装在正常关闭窗口后出现 Windows 进程退出码 0xC0000005。尚未定位到单独模块或组合，不把这一现象转成两两互斥。没有将一次启动、某次狩猎或静态无重叠认定为所有场景兼容。

## 运行时报告联测 / Runtime report integration

2026-12-30 在 Windows x64 用 [Relink #80 的 v1 导出器](https://github.com/MHRelink/MHGUXX-Relink/blob/199b128fdb4708c745d921a9bbe163cc867b4b0e/runtime/runtime_mod_report.inc) 和模拟宿主状态生成 9 份本地报告。覆盖计数开关、版本前缀、注册拒绝、此前成功的批次、加载失败、等待注册、适配器不可用、反转顺序和停用。兼容库能区分已接受内容与 SDK 预留，单模块筛选保留关联互斥。正反两次对照和 3 份草稿检查通过。原始报告及宿主代码未入库。

可运行 `python -m unittest discover -s tests -p test_runtime.py` 复核[合成场景](../tests/test_runtime.py)。例如预留道具 2991 后批次被拒绝，预留仍可查，但不产生已接受的道具归属。这些是工具间的格式和判定测试，未验证游戏内 F1 操作、真实 MOD 效果或 Android 设备。

The Windows checks used the v1 C exporter with simulated host state. Nine local captures, both comparison directions and three candidate drafts were checked. The repeatable Python fixtures exercise the same distinctions without shipping captures or upstream code. In-game export, gameplay effects and Android hardware remain untested.

## English summary

The initial inventory covered 28 team modules and nine modules from RM-API-MOD. See the [current report](../REPORT.md) for later registrations. Release manifests take precedence over stale installations. Monster-Ports aliases are grouped by their runtime owner. Three original conflicts were investigated. Rise LS 3.8 resolves the sword slots. Two original combinations still require [local overlays](fixes.md). The item table failure was reproduced in both orders. The sword-slot conflict was reproduced in both orders with Rise 3.7 and HS 0.54.0 on Windows. Hammer data shares an ARC member. The additional stock-table warning for the shared Harudomerugu runtime is advisory only.

No blanket validation of Android, multiplayer, saving, every action or all combinations is implied. The unresolved exit anomaly has no assigned culprit.

# 首批依据与边界 / Initial evidence and limits

2026-12-30，GU 1.4.0。本仓库汇总本地可复核的元数据，原始日志、游戏资源与保存数据均留在各自项目。每份 mod.json 的 evidence 说明各项来源。完整编号和位置见[当前报告](../REPORT.md)。

## 登记范围 / Scope

- 正式交付清单与普通、太刀专用入口去重，共 28 个自制 Runtime ID，包含停用的曙光大锤 0.8.9。当前崛起太刀按 3.8、崛起斩斧按 2.7.0 登记，资源路径对照现行构建脚本。显示版本以 mod.ini 为准。
- RM-API-MOD 的 9 项按内部 ID 识别。崛起大剑的目录名为 4.06，清单为 4.6.0。黑伤 AQ054 清单为 0.54.0。未从文件夹名推断版本或作者。各模块负责人可在 PR 认领。
- Monster-Ports 的六条自制物种记录链接到已有模块，另五条预留归入眠鸟、司银龙两个共享运行模块。只作为跨库对照，不算成五个新 MOD。地图、三组报酬号、任务和物种派生路径与[登记工具](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/main/tools/registry.py)一致。
- 未将测试探针、旧 Forge 合作版、同 ID 早期接口样例、单独配套资源、非本团队装机项或已转交的作品列为新的交付。曙光大锤 0.9、狩猎笛 rise-hh 和操虫棍 rise-ig 为在研候选，待正式交付再更新。

## 证据来源 / Sources

| 来源 | 范围 |
|---|---|
| RM-API-20261229 | Windows Relink 3f0d1a5d。own、wide、outside、hsfirst 等实采表。优先使用被测模块成功注册的场次。未将旧版双刀、太刀、盾斧、斩斧的入口套给新版。 |
| 九模块设置 | Windows 1.0-preview。使用与现行版本匹配的注册记录。斩斧另取 2.7.0 的持武场次，补全 15 项注册。 |
| 曙光大锤 0.8.9 | 2026-12-30 单独隔离启动，Windows 1.0-preview，60 fps 设置。实采 18 个函数 Hook 和 7 个补丁。正常退出，未进任务。 |
| 现行源码与清单 | 任务合集按 1.3.0 的 7 个入口登记。怪物血条使用 HUD 接口。六只怪物关联 Monster-Ports，并对照 content.json 的物种和任务。 |
| 资源 | 只录入路径和已确认修改的内部条目。秘传珠的三份语言 ARC 已确认修改 Kitchen。未声明的 ARC 条目、裸内存改写、延迟挂载与配置分支仍需复核。 |

## 边境武器风格 2.0.0 / Frontier 2.0.0

- `frontier-five` 在原 ID 下升级。Windows GU 1.4.0 的 35b4798b-frontier1 诊断构建实采 14 个 RM 回调、46 处 8 字节托管补丁和 1 个 4 字节虚表项。61 行与登记逐行核对，包含阶段、优先级和长度。原控制器内部 71 个请求合并为 53 处，内部回调不另算对外注册。
- GU 适配层按需启用的伤害入口 `0x177290`、`0x177334` 及部位选择入口 `0x16c2f4` 归宿主管理。三处各按 8 字节比对，未与当前登记重合。接口与实现以 Relink 为准。
- 10–18、50033–50039、51002、51003、51212 共 19 个风格。另登记 W16–18、图标 253–255、10 个装备号（含爆速斧 6 个旧档占位号）。未复用上一版自制装备号。
- 26 个资源文件中有 23 个逐个核对来源摘要。另 3 个对照 GU 原版 ARC 的成员名、类型和内容。`player\mot\fz19_hammer` 含 69 个独立槽，51002 的 30 招全部指向该动作库。`rise-hammer` 0.8.9 和本版只共用 W02 容器，保留合并复核提示。
- 与另外 36 项逐对复核。7 个模块在 8 处地址有 22 条同址提示。`0x268818`、`0x308b3c` 只消费本风格的操作。`0x28bbc`、`0x28cf8` 为霸玉重弩暂存并恢复字段。`0x178b00`、`0xe1fe4`、`0x64571c` 在下游完成后处理。`0x2f0670` 仍调用下游。未豁免其他模块的重合项。
- Windows 上用 7 个隔离测试模块模拟上述 23 条回调登记。秘传珠在同一位置有两个优先级，报告按模块与地址合并为 22 条。前后两种顺序各回放大锤、长枪、爆速斧、霸玉重弩和霸玉弓。10 场均正常退出，每种顺序都触发全部 23 项，采样的进入与返回计数一致。额外提供公共 W02 动作库时，两种顺序都能合并并播放极之型私有动作。测试模块只调用下游或观察结果，未运行这 7 个第三方模块的完整玩法。
- 另在隔离目录加载秘传珠 0.9.27、移动喝药、眠鸟、司银龙和本版，复测任务 11914002。登记库内的秘传珠 0.9.21 是另一版本，保留原来的冲突记录。

## 原包复现与历史证据 / Original releases

修复及实测范围见[三组兼容修复](fixes.md)。当前太刀已升级到 3.8，下述 3.7 为回归对照。

1. **蛮颚龙与秘传珠**。两种顺序都在初始化报原版道具表不符，实得 3188 行。另有 3180 至 3187 的目录占用冲突。调整顺序不能修复，遇到退出提示不要保存。
2. **崛起太刀与黑伤**。Windows 1.0-preview 上太刀 3.7 与黑伤 0.54.0 两种顺序均复现。黑伤先装时太刀拒绝外部虚表，太刀先装时黑伤未安装战斗 Hook。两场均正常退出，加载摘要不能代表功能正常。
3. **曙光大锤与极之型五武器 1.2.0**。w02.arc 内 player/mot/w02/w02 被双方改写，依据为 ARC 差异及构建源码，原包未做实机同场判断。补丁后已在 Windows 复测。
4. **秘传珠与司银龙预留**。两种司银龙共享运行包并登记额外素材，原版表要求产生复核提示。没有该组合的初始化结论。

旧记录中若干大规模混装在正常关闭窗口后出现 Windows 进程退出码 0xC0000005。尚未定位到单独模块或组合，不把这一现象转成两两互斥。没有将一次启动、某次狩猎或静态无重叠认定为所有场景兼容。

## English summary

The release inventory is 28 team modules and nine modules from RM-API-MOD. Release manifests take precedence over stale installations. Monster-Ports aliases are grouped by their runtime owner. Three original conflicts were investigated. Rise LS 3.8 resolves the sword slots. Frontier 2.0.0 isolates all 69 hammer clips in a private W02 bank. Anjanath with gu-levels still requires the [item overlay](fixes.md). The item table failure was reproduced in both orders. The sword-slot conflict was reproduced in both orders with Rise 3.7 and HS 0.54.0 on Windows. Frontier 1.2.0 shared an ARC member with Rise Hammer. The current pair shares the container only. All 61 registrations of Frontier 2.0.0 were observed on Windows. The 22 hook overlaps at eight locations remain visible for review. Ten offline runs exercised all 23 peer registrations in both orders with passive test handlers and an extra W02 bank. This checks chaining and archive merging only. The separate live quest with gu-levels 0.9.27 does not cover the registered 0.9.21 release. The additional stock-table warning for the shared Harudomerugu runtime is advisory only.

No blanket validation of Android, multiplayer, saving, every action or all combinations is implied. The unresolved exit anomaly has no assigned culprit.

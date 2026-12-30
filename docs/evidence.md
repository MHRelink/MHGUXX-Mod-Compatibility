# 首批依据与边界 / Initial evidence and limits

2026-12-30，GU 1.4.0。本仓库汇总本地可复核的元数据，原始日志、游戏资源与保存数据均留在各自项目。每份 mod.json 的 evidence 说明各项来源。完整编号和位置见[当前报告](../REPORT.md)。

## 登记范围 / Scope

- 正式交付清单与普通、太刀专用入口去重，共 29 个自制 Runtime ID，包含停用的曙光大锤 0.8.9。崛起太刀按 3.7、崛起斩斧按 2.7.0 登记，资源路径对照现行构建脚本。显示版本以 mod.ini 为准。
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

## 重点组合 / Cases

1. **蛮颚龙与秘传珠**。两种顺序都在初始化报原版道具表不符，实得 3188 行。另有 3180 至 3187 的目录占用冲突。调整顺序不能修复，遇到退出提示不要保存。
2. **崛起太刀与黑伤**。太刀 3.3 双向初始化实测先装者生效，后装者战斗功能缺失。3.7 的独立记录仍占同两槽。当前组合按占用拦截，未宣称完成 3.7 同场验证。
3. **御龙与弓箭**。两种次序都观察到后一方回写 r1、r2。游戏的绝对入口为 0x0073a0f8，在表中为 +0x53a0f8。将御龙的 Charge.WindupSpeedMultiplier 由 2.5 调到 1 可去除此入口，代价是恢复原版前摇。未证实可见动作异常。
4. **曙光大锤与极之型五武器**。w02.arc 内 player/mot/w02/w02 被双方改写，依据为 ARC 差异及构建源码，未做实机同场判断。
5. **御龙与狱狼龙**。御龙的 AROUND 入口落在狱狼龙 8 字节独占范围内，按规则保守拦截。御龙源码已有针对狱狼龙的续接检查，尚需两种次序、命中和续接实测。
6. **秘传珠与司银龙预留**。两种司银龙共享运行包并登记额外素材，原版表要求产生复核提示。没有该组合的初始化结论。

旧记录中若干大规模混装在正常关闭窗口后出现 Windows 进程退出码 0xC0000005。尚未定位到单独模块或组合，不把这一现象转成两两互斥。没有将一次启动、某次狩猎或静态无重叠认定为所有场景兼容。

## English summary

The initial release inventory is 29 team modules and nine modules from RM-API-MOD. Release manifests take precedence over stale installations. Monster-Ports aliases are grouped by their runtime owner. Five combinations trigger blocking rules. The item table failure was reproduced in both orders. The sword-slot conflict is based on current ownership plus an older paired test. The bow overlap was observed at register level. Hammer data shares an ARC member. The riding and Stygian overlap remains a conservative hold pending chain tests. The additional stock-table warning for the shared Harudomerugu runtime is advisory only.

No blanket validation of Android, multiplayer, saving, every action or all combinations is implied. The unresolved exit anomaly has no assigned culprit.

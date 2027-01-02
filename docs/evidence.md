# 首批依据与边界 / Initial evidence and limits

2026-12-30，GU 1.4.0。本仓库汇总本地可复核的元数据，原始日志、游戏资源与保存数据均留在各自项目。每份 mod.json 的 evidence 说明各项来源。完整编号和位置见[当前报告](../REPORT.md)。

## 登记范围 / Scope

- 正式交付清单与普通、太刀专用入口去重，共 28 个自制 Runtime ID，包含停用的曙光大锤 0.8.9。崛起太刀按 3.8、崛起斩斧按 2.7.0 登记，资源路径对照现行构建脚本。显示版本以 mod.ini 为准。
- RM-API-MOD 的 9 项按内部 ID 识别。崛起大剑的目录名为 4.06，清单为 4.6.0。黑伤 AQ054 清单为 0.54.0。未从文件夹名推断版本或作者。各模块负责人可在 PR 认领。
- Monster-Ports 的六条自制物种记录链接到已有模块，另五条预留归入眠鸟、司银龙两个共享运行模块。只作为跨库对照，不算成五个新 MOD。地图、三组报酬号、任务和物种派生路径与[登记工具](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/main/tools/registry.py)一致。
- 未将测试探针、旧 Forge 合作版、同 ID 早期接口样例、单独配套资源、非本团队装机项或已转交的作品列为新的交付。曙光大锤 0.9、狩猎笛 rise-hh 和操虫棍 rise-ig 为在研候选，待正式交付再更新。

## 后续登记 / Additional registrations

- [#2](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/2) 增加 `fadongjineng-rm` 2.1.0。作者声明只读显示技能，未申报 Hook、写入或资源占用。The author reports a read-only skill HUD with no hook, write or resource claims.
- [#3](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/3) 增加 `dianshu-rm` 3.1.0。作者报告与 `gu-levels` 两种顺序均因道具 2991 重复而拒绝注册。与 `anjanath-lab` 的冲突依据为 3180–3187 号段重叠。两组互斥记录已转入[旧版档案](../retired/dianshu-rm/exclusive.json)；归档内部差异尚未逐条列出。
- 本次撤回 `dianshu-rm` 3.1.0 的登记：项目已回退到 Forge 精简 v3 开发线，暂停该 Runtime Mods 交付。`mods/dianshu-rm` 及对应的两组互斥记录一并撤下；此前 PR #3 和已发布包仅作为历史记录保留。
- 外部 Forge 秘传珠包不登记为 Runtime ID。该包 2026-12-31 的构建把 8 颗尾部珠从 `3180–3187` 迁到 `3192–3199`，`3180–3187` 留给 `anjanath-lab@1.1.0`，`3510–3517` 留给尚未发布的 v1.2 候选。见[外部 Forge 编号让位记录](forge-dianshu.md)；本库不托管其安装包，Forge 产物也未通过本库兼容检查器验证。

The author of #3 reported duplicate item 2991 in both load orders with `gu-levels`. The Anjanath restriction is based on overlapping item IDs 3180–3187. Both exclusions remain in the [archive](../retired/dianshu-rm/exclusive.json). Archive member changes remain unverified.

This change retires the `dianshu-rm` 3.1.0 registration. The project has returned to the Forge compact-v3 development line and paused this Runtime Mods delivery. Its metadata and two exclusion records are removed; PR #3 and previously published packages remain historical records only.

An external Forge jewel build is not a Runtime ID and is not registered here. Its 2026-12-31 build relocates the eight tail jewels from `3180–3187` to `3192–3199`, leaving `3180–3187` for `anjanath-lab@1.1.0` and `3510–3517` for the unpublished v1.2 candidate. This is an item-ID and save-layout record only: no Forge binary is hosted here, and the existing Runtime conflict records are unchanged. See the [external Forge compatibility record](forge-dianshu.md).

## 证据来源 / Sources

| 来源 | 范围 |
|---|---|
| RM-API-20261229 | Windows Relink 3f0d1a5d。own、wide、outside、hsfirst 等实采表。优先使用被测模块成功注册的场次。未将旧版双刀、太刀、盾斧、斩斧的入口套给新版。 |
| 九模块设置 | Windows 1.0-preview。使用与现行版本匹配的注册记录。斩斧另取 2.7.0 的持武场次，补全 15 项注册。 |
| 曙光大锤 0.8.9 | 2026-12-30 单独隔离启动，Windows 1.0-preview，60 fps 设置。实采 18 个函数 Hook 和 7 个补丁。正常退出，未进任务。 |
| 现行源码与清单 | 任务合集按 1.3.0 的 7 个入口登记。怪物血条使用 HUD 接口。六只怪物关联 Monster-Ports，并对照 content.json 的物种和任务。 |
| 资源 | 只录入路径和已确认修改的内部条目。秘传珠的三份语言 ARC 已确认修改 Kitchen。未声明的 ARC 条目、裸内存改写、延迟挂载与配置分支仍需复核。 |

## 边境极之型 2.2.1 / Frontier 2.2.1

- `frontier-five` 保留原 11 风格和 43 条入口及补丁。新增 13 个防具链式回调及 1 个排队更新事件，合计 57 行。武器和防具只提交一次内容。观测与验证范围见[本版记录](../sources/frontier-five/验证记录.md)。
- 新增防具系列 1586、1587 和技能 671、672，20 个专用 ARC 的 68 个逻辑路径来自成员表。沿用独立 W02 和 W12 动作库。怪物、素材与任务编号由原项目持有，武器包不分发这些内容。没有可选的 `mhfz-em140` 时保留已有防具，省略 ZX 配方。
- 斩味变化按有符号 32 位值判断。WASM 模拟验证外部恢复、固定消耗、会心输入的条件还原和两种嵌套顺序。兼容检查保留共享回调与 ARC 提示。
- Wine 11 隔离运行点数制秘传珠 0.9.28、司银龙 0.8.0 WASM 和本版武器包。正反启用名单均由宿主将武器包排在两个依赖之后。一次通过加工商强化 ZX 轻甲并保存，另一次用本地观测模块记录太刀五件套效果。安卓真机与联机未测。

Frontier 2.2.1 retains the original 11 styles and private hammer and horn banks. The same WASM adds two armor series and 20 dedicated archives. The monster and quest modules remain external. Two list orders were exercised offline with the points variant of gu-levels and the WASM build of mhfz-em140 on Wine. Android hardware and multiplayer remain untested.

## 边境武器风格 2.0.1 / Frontier 2.0.1

- `frontier-five` 保持原运行 ID，正式登记改为 11 风格版。保留 Newtype 风格 10–17，以及极之型 51002、51003、51212。速爆斧风格 18 和全部 50033–50039 霸玉风格已从登记、控制器、资源、图标、装备和动作库中删除。
- 新登记包含 8 个来源控制器、36 个唯一请求位置、8 个 RM 回调和 35 个 8 字节托管补丁。没有盾斧虚表写入。服务入口 `0x177290`、`0x177334` 和 `0x16c2f4` 由 GU 适配层管理，没有作为本模块写入登记。
- W16/W17 保留四件装备和两个图标。W02 使用 `player\mot\fz19_hammer` 私有动作库，W12 使用 `player\mot\fz19_horn` 私有动作库。三个 RM 风格共 99 招，W12 保留 60 个动作槽和 154 个带类型成员。
- 本地复编从完整 2.0.0 玩家包中严格提取 8 个保留控制器段，并核对原包 ZIP、WASM、13 个 Newtype 资源和每个控制器段摘要。最终 2.0.1 WASM、ZIP、RMOD 和源码包均由构建脚本生成。该复编输入是已链接控制器段，不替代缺失的指定 Newtype 7z 原始包。
- 兼容登记复核为 40 个模块、0 条阻断、652 条提示。保留 `after = gu-levels` 和旧模块互斥配置。两处共享入口仍列入复核，未新增豁免。
- 2.0.1 当时的 Linux Relink/WAMR 和 ARM 隔离回放覆盖三种秘传珠 0.9.28 成品，每种各测两种启用名单顺序。宿主实际先加载秘传珠。每组登记 684 个物品并核对 35 处补丁，512 次防御组合和 12 次长枪防御均保留下游调用。追加六个模拟模块的两种顺序中，每组斩斧 16 次调用有 4 次接管、12 次透传。接管时宿主按预期报告短路。
- 另用 GU 交易逻辑核对 25 笔购买、制作和强化。游戏分发、部分原生服务及玩家状态由测试环境提供。未实测其他六个模组的完整玩法、Windows、Android、联机或旧档迁移。

### 历史记录 / Frontier 2.0.0

- `frontier-five` 在原 ID 下升级。Windows GU 1.4.0 的 35b4798b-frontier1 诊断构建实采 14 个 RM 回调、46 处 8 字节托管补丁和 1 个 4 字节虚表项。61 行与登记逐行核对，包含阶段、优先级和长度。原控制器内部 71 个请求合并为 53 处，内部回调不另算对外注册。
- GU 适配层按需启用的伤害入口 `0x177290`、`0x177334` 及部位选择入口 `0x16c2f4` 归宿主管理。三处各按 8 字节比对，未与当时登记重合。接口与实现以 Relink 为准。
- 10–18、50033–50039、51002、51003、51212 共 19 个风格。另登记 W16–18、图标 253–255、10 个装备号（含爆速斧 6 个旧档占位号）。未复用上一版自制装备号。
- 26 个资源文件中有 23 个逐个核对来源摘要。另 3 个对照 GU 原版 ARC 的成员名、类型和内容。`player\mot\fz19_hammer` 含 69 个独立槽，51002 的 30 招全部指向该动作库。`rise-hammer` 0.8.9 和本版只共用 W02 容器，保留合并复核提示。
- 最初与其余 36 项逐对复核。当时对照其余 39 个模块，仍有 7 个模块在 8 处地址产生 22 条同址提示。`0x268818`、`0x308b3c` 只消费本风格的操作。`0x28bbc`、`0x28cf8` 为霸玉重弩暂存并恢复字段。`0x178b00`、`0xe1fe4`、`0x64571c` 在下游完成后处理。`0x2f0670` 仍调用下游。未豁免其他模块的重合项。
- Windows 上用 7 个隔离测试模块模拟上述 23 条回调登记。该场次的模拟回调在同一位置有两个优先级，报告按模块与地址合并为 22 条。前后两种顺序各回放大锤、长枪、爆速斧、霸玉重弩和霸玉弓。10 场均正常退出，每种顺序都触发全部 23 项，采样的进入与返回计数一致。额外提供公共 W02 动作库时，两种顺序都能合并并播放极之型私有动作。测试模块只调用下游或观察结果，未运行这 7 个第三方模块的完整玩法。

## 兼容验证 / Compatibility checks

修复及实测范围见[三组兼容修复](fixes.md)。当前太刀已升级到 3.8，下述 3.7 为回归对照。

1. **秘传珠、蛮颚龙与司银龙**。对[秘传珠 0.9.28](gu-levels-0.9.28.md)三个独立 WASM 包，先单包运行，再用两组怪物素材数据构造登记模块。在 Linux Relink/WAMR 下分别让素材先登记、珠子先登记。每种顺序覆盖独立、WPN9、EQM1 三种配置，18 组均核对了 684 个珠子包物品、8 个蛮颚龙素材和 6 个司银龙素材的登记。另核对复合珠配方、材料及金钱扣除、失败时库存不变。完整怪物成品包未参与测试。
2. **崛起太刀与黑伤**。Windows 1.0-preview 上太刀 3.7 与黑伤 0.54.0 两种顺序均复现。黑伤先装时太刀拒绝外部虚表，太刀先装时黑伤未安装战斗 Hook。两场均正常退出，加载摘要不能代表功能正常。
3. **曙光大锤与极之型五武器 1.2.0**。w02.arc 内 player/mot/w02/w02 被双方改写，依据为 ARC 差异及构建源码，原包未做实机同场判断。补丁后已在 Windows 复测。
4. **曙光大锤 0.9 Native 与崛起大剑 4.18.0 WASM**。Windows 隔离实测覆盖两种加载顺序、装备箱、切书、任务派生和单开对照。大锤 0.9 有多个构建，见[构建指纹与测试范围](hammer-09-gs-418.md)。

旧记录中若干大规模混装在正常关闭窗口后出现 Windows 进程退出码 0xC0000005。尚未定位到单独模块或组合，不把这一现象转成两两互斥。没有将一次启动、某次狩猎或静态无重叠认定为所有场景兼容。

## 运行时报告联测 / Runtime report integration

2026-12-30 在 Windows x64 用 [Relink #80 的 v1 导出器](https://github.com/MHRelink/MHGUXX-Relink/blob/199b128fdb4708c745d921a9bbe163cc867b4b0e/runtime/runtime_mod_report.inc) 和模拟宿主状态生成 9 份本地报告。覆盖计数开关、版本前缀、注册拒绝、此前成功的批次、加载失败、等待注册、适配器不可用、反转顺序和停用。兼容库能区分已接受内容与 SDK 预留，单模块筛选保留关联互斥。正反两次对照和 3 份草稿检查通过。原始报告及宿主代码未入库。

可运行 `python -m unittest discover -s tests -p test_runtime.py` 复核[合成场景](../tests/test_runtime.py)。例如预留道具 2991 后批次被拒绝，预留仍可查，但不产生已接受的道具归属。这些是工具间的格式和判定测试，未验证游戏内 F1 操作、真实 MOD 效果或 Android 设备。

The Windows checks used the v1 C exporter with simulated host state. Nine local captures, both comparison directions and three candidate drafts were checked. The repeatable Python fixtures exercise the same distinctions without shipping captures or upstream code. In-game export, gameplay effects and Android hardware remain untested.

## English summary

The initial inventory covered 28 team modules and nine modules from RM-API-MOD. See the [current report](../REPORT.md) for later registrations. Release manifests take precedence over stale installations. Monster-Ports aliases are grouped by their runtime owner. Three original conflicts were investigated.

- Rise LS 3.8 resolves the sword-slot conflict reproduced in both orders with Rise 3.7 and HS 0.54.0 on Windows.
- The three [gu-levels 0.9.28 builds](gu-levels-0.9.28.md) passed headless Linux Relink/WAMR checks using Anjanath and Harudomerugu material fixtures. Both registration orders and three service configurations covered 698 distinct items and the relocated jewel recipes. The fixtures do not exercise full monster packages.
- Frontier 2.0.1 retains styles 10–17, 51002, 51003 and 51212. Accel Axe and all Hagyoku styles, resources, equipment and controllers were removed. The build links eight retained controller segments, keeps private W02 and W12 motion banks, and passes the static checks, 25 trade replays and isolated Relink/WAMR tests with all three gu-levels variants in both list orders. Windows, Android, multiplayer, full gameplay and legacy-save migration remain untested.

No blanket validation of Android, multiplayer, saving, every action or all combinations is implied. The unresolved exit anomaly has no assigned culprit.

# 边境极之型 2.2.1

MHGU 1.4.0 · MHGUXX-Relink Runtime Mods API 1 · `frontier-five`

[安装与升级](辿异司银龙防具/docs/说明.txt) · [防具制作、强化与技能](辿异司银龙防具/docs/防具制作与强化.md) · [兼容与验证](辿异司银龙防具/docs/兼容与验证.md) · [完整复编](整合复编.md)

玩家只安装 `边境极之型_单WASM_2.2.1.zip`。电脑和安卓共用这个 ZIP。包内的一个 WASM 负责武器、11 个风格、制作与强化、辿异司银龙 ZX 防具以及套装技能。资源与入口都在 `runtime_mods/frontier-five/` 下。已用 Wine 离线运行 Windows x64 版 Relink，安卓未做真机测试。

| 编号 | 内容 |
|---|---|
| 风格 10–15 | 极之型大剑、双剑、太刀、斩斧、片手剑、铳枪 |
| 风格 16、17 | 磁斩锤、穿龙棍及四件武器 |
| 风格 51002、51003、51212 | 极之型大锤、长枪、狩猎笛 |
| 防具系列 1586、1587 | 剑士和射手各五件，男女共 20 份模型 |
| 扩展技能 671、672 | 剑神+3、幕无强化 |

已有的独立司银龙包 `mhfz-em140` 0.8.0 或以上提供怪物素材。单独使用武器包时保留武器、风格和已有防具。启用司银龙包并重启后开放 ZX 生产、强化配方。原怪物包、酒馆任务合集与自定义任务表均保持独立。

从 2.2.0 升级时，备份后替换武器包即可。从 2.1.0 升级时先备份，移出旧 `frontier-five` 和独立防具 `mhfz-harudo-zx`，再解压新包。不要同时使用重复风格或同 ID 的旧 RMOD。秘传珠 `gu-levels` 可选，加载在本包前面。保留 Relink 的 ARC 合并功能。

在源码目录运行 `bash 本地复编.sh`。外部输入路径和 Windows、安卓通用构建方法见 [REBUILD.md](REBUILD.md)。原武器代码由 super-wzk 和 mhgu-mods 贡献者提供，见 [MIT 许可](docs/LICENSE)。Relink SDK 采用[木兰宽松许可证 2.0](tools/relink/LICENSE)。游戏资源的权利归各自权利人所有，源码 ZIP 不含模型原档、原版客户端或存档。

## 2.2.1 兼容更新

共享斩味接口读取完整的有符号 32 位变化量，避免将正回复值截断成负数。大锤与狩猎笛继续使用各自的独立动作库。兼容登记保留原武器入口，新增两系防具、两个技能、20 个模型路径与 14 条回调或事件登记。武器包只引用已有的怪物素材编号。

## Installation

Use the same player ZIP on desktop and Android with a WASM-enabled Relink for MHGU 1.4.0. Close the game, back up saves and sidecars, and replace the old `frontier-five` directory. Remove the obsolete standalone `mhfz-harudo-zx` before upgrading from 2.1.0. Keep your existing monster and quest packages. The separate `mhfz-em140` module (0.8.0 or later) supplies ZX crafting materials. Existing armor remains available without it. Android hardware is untested.

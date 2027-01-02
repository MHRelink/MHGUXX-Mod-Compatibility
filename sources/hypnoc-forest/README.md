# 树海三种眠鸟 · 0.4.0

眠鸟、苍眠鸟和苍白眠鸟在树海 7 区出现。从营地经 6 区前往。三种形态共用地图 78 和这一个运行目录，每种都有独立的任务、图标和完成记录。破嘴后可拾取一次落物，本体可剥取三次。共登记 53 种素材。

[战斗控制器](main.c) · [任务构建](build.py) · [任务文本](birds.py) · [资源生成](assets.py) · [区域切换](routes.py)

| 形态与登记 | 物种 | 星级 | 任务号 | 素材数 |
|---|---:|---:|---:|---:|
| [眠鸟 / Hypnocatrice](ports/hypnoc-forest/port.json) | 174 | G★1 | 11974001 | 30 |
| [苍眠鸟 / Breeding Hypnocatrice](ports/mhfz-em078/port.json) | 430 | G★2 | 11974002 | 12 |
| [苍白眠鸟 / Silver Hypnocatrice](ports/mhfz-em082/port.json) | 686 | G★3 | 11974003 | 11 |

## 构建

**单 WASM 版 1.2.0** 将本控制器与另外两组怪物一起链接到 [mhfz-em140](../../shared/fz-monters/src/combat/mod.ini)。按[单包构建说明](../../shared/fz-monters/README.md)运行 `tools/package_wasm.py --test`，使用包内的 `mhfz-em140/` 和 `hunt-collections/`。合并版支持[怪物自动锁敌和补充特效](../../shared/fz-monters/docs/特效还原.md)。下文版本号、目录和后端选择只适用于[旧独立版源码](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/2da678e2325d21aeacb24764657e9e5983ad2e37/shared/fz-monters)。

从兼容库根目录使用[共享工程的组装与构建命令](../../shared/fz-monters/README.md)。三个模块共用任务、报酬、原生适配器和部分战斗代码，需要按原工程的相对路径组装后编译。运行目录为 `runtime_mods/hypnoc-forest`。选择 [WASM](mod.ini) 或 [Windows x64 原生 ABI 17](windows/mod.ini) 中的一种。

[正式登记](../../mods/hypnoc-forest/mod.json) · [任务、权重与实测范围](../../docs/fz-monters/README.md) · [导出工具](../../shared/fz-monters/tools/item_export/README.md)

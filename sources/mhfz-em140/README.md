# 司银龙与辿异种司银龙 · 0.8.0

普通种在雪山 8 区，辿异种在圣域 1 区。两种形态使用同一运行目录，各可剥取四次。辿异种可断尾剥取一次。共登记 32 种素材，沿用 23140–23145 六个旧编号。

[战斗控制器](main.c) · [任务构建](build.py) · [战斗判定](combat.py) · [选招](fz_ai.py) · [特效](effects.py)

| 形态与登记 | 物种 | 星级 | 任务号 | 素材数 |
|---|---:|---:|---:|---:|
| [司银龙 / Harudomerugu](ports/mhfz-em140/port.json) | 330 | G★1 | 11914001 | 16 |
| [辿异种司银龙 / Zenith Harudomerugu](ports/mhfz-em140-zenith/port.json) | 586 | G★4 | 11914002 | 16 |

## 构建

**单 WASM 版 1.2.0** 将本控制器与另外两组怪物一起链接到 [mhfz-em140](../../shared/fz-monters/src/combat/mod.ini)。按[单包构建说明](../../shared/fz-monters/README.md)运行 `tools/package_wasm.py --test`，使用包内的 `mhfz-em140/` 和 `hunt-collections/`。合并版支持[怪物自动锁敌和补充特效](../../shared/fz-monters/docs/特效还原.md)。下文版本号、目录和后端选择只适用于[旧独立版源码](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/2da678e2325d21aeacb24764657e9e5983ad2e37/shared/fz-monters)。 旧司银龙和新版共用运行 ID。更新前移出旧目录，保持原武器包不变。

从兼容库根目录使用[共享工程的组装与构建命令](../../shared/fz-monters/README.md)。三个模块共用任务、报酬、原生适配器和部分战斗代码，需要按原工程的相对路径组装后编译。运行目录为 `runtime_mods/mhfz-em140`。选择 [WASM](mod.ini) 或 [Windows x64 原生 ABI 17](windows/mod.ini) 中的一种。

[正式登记](../../mods/mhfz-em140/mod.json) · [任务、权重与实测范围](../../docs/fz-monters/README.md) · [导出工具](../../shared/fz-monters/tools/item_export/README.md)

# 司银龙与辿异种司银龙 · 0.8.0

普通种在雪山 8 区，辿异种在圣域 1 区。两种形态使用同一运行目录，各可剥取四次。辿异种可断尾剥取一次。共登记 32 种素材，沿用 23140–23145 六个旧编号。

[战斗控制器](main.c) · [任务构建](build.py) · [战斗判定](combat.py) · [选招](fz_ai.py) · [特效](effects.py)

| 形态与登记 | 物种 | 星级 | 任务号 | 素材数 |
|---|---:|---:|---:|---:|
| [司银龙 / Harudomerugu](ports/mhfz-em140/port.json) | 330 | G★1 | 11914001 | 16 |
| [辿异种司银龙 / Zenith Harudomerugu](ports/mhfz-em140-zenith/port.json) | 586 | G★4 | 11914002 | 16 |

## 构建

从兼容库根目录使用[共享工程的组装与构建命令](../../shared/fz-monters/README.md)。三个模块共用任务、报酬、原生适配器和部分战斗代码，需要按原工程的相对路径组装后编译。运行目录为 `runtime_mods/mhfz-em140`。选择 [WASM](mod.ini) 或 [Windows x64 原生 ABI 17](windows/mod.ini) 中的一种。

[正式登记](../../mods/mhfz-em140/mod.json) · [任务、权重与实测范围](../../docs/fz-monters/README.md) · [导出工具](../../shared/fz-monters/tools/item_export/README.md)

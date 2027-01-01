# 凍王龍 · 雪山冻王 · 0.1.0

在旧时代怪物 G★4 接取，跟随任务 11408 开放。目标在雪山 8 区，图标 19850。可剥取四次、断尾剥取一次，破角和破翼另有部位报酬。登记 16 种素材。原服动作 190–195 与当前轨道不兼容，未移植。

[战斗控制器](main.c) · [任务构建](build.py) · [选招与动作](behavior.py) · [冰攻击与音效](frost.py) · [战斗测试](test_combat.js)

| 形态与登记 | 物种 | 星级 | 任务号 | 素材数 |
|---|---:|---:|---:|---:|
| [凍王龍 / Toa Tesukatora](ports/mhfz-em150/port.json) | 150 | G★4 | 11915001 | 16 |

## 构建

从兼容库根目录使用[共享工程的组装与构建命令](../../shared/fz-monters/README.md)。三个模块共用任务、报酬、原生适配器和部分战斗代码，需要按原工程的相对路径组装后编译。运行目录为 `runtime_mods/mhfz-em150`。选择 [WASM](mod.ini) 或 [Windows x64 原生 ABI 17](windows/mod.ini) 中的一种。

[正式登记](../../mods/mhfz-em150/mod.json) · [任务、权重与实测范围](../../docs/fz-monters/README.md) · [导出工具](../../shared/fz-monters/tools/item_export/README.md)

# 凍王龍 · 雪山冻王 · 0.1.0

在旧时代怪物 G★4 接取，跟随任务 11408 开放。目标在雪山 8 区，图标 19850。可剥取四次、断尾剥取一次，破角和破翼另有部位报酬。登记 16 种素材，编号 23260–23275。

[战斗控制器](main.c) · [任务构建](build.py) · [选招与动作](behavior.py) · [冰攻击与音效](frost.py) · [战斗测试](test_combat.js)

| 形态与登记 | 物种 | 星级 | 任务号 | 素材数 |
|---|---:|---:|---:|---:|
| [凍王龍 / Toa Tesukatora](ports/mhfz-em150/port.json) | 150 | G★4 | 11915001 | 16 |

## 构建

从兼容库根目录使用[共享工程的组装与构建命令](../../shared/fz-monters/README.md)。三个模块共用任务、报酬、原生适配器和部分战斗代码，需要按原工程的相对路径组装后编译。运行目录为 `runtime_mods/mhfz-em150`。选择 [WASM](mod.ini) 或 [Windows x64 原生 ABI 17](windows/mod.ini) 中的一种。

[正式登记](../../mods/mhfz-em150/mod.json) · [任务、权重与实测范围](../../docs/fz-monters/README.md) · [导出工具](../../shared/fz-monters/tools/item_export/README.md)

## 可选猎人姿势轨道

0.1.0 成品沿用原有动作。需要核对导入数据时，可在组装后的工程根目录单独构建测试版。使用带有 `sdk/runtime-mod/rmod_grip.py` 和 `grip_tracks` 支持的 Relink 源码，已核对提交 `991920ba`。本地需另备有权使用的未封装 em150 MOT，文件摘要见[导入器](hunter_tracks.py)。

```bash
FZ_BUILD="$PWD/build-tracks" FZ_RELINK="../MHGUXX-Relink" \
  FZ_TOA_HUNTER_MOT="../inputs/mot.bin" python3 -B src/toa/build.py
FZ_BUILD="$PWD/build-tracks" node src/toa/test_combat.cjs
```

导入器把下半身 190–195 和上半身 390–395 配成 6 条轨道，共 676 帧。每条轨道使用 19 个关节，保留 GU 的关节 13。编号只在本控制器内有效。它们不占用全局动作库、额外挂钩或物品编号。已核对生成内容和 WASM 战斗回归，尚未接入抓取触发或验证游戏内播放。正式构建请保持 `FZ_TOA_HUNTER_MOT` 未设置。

# 凍王龍 · 雪山冻王 · 0.2.0

在旧时代怪物 G★4 接取，跟随任务 11408 开放。目标在雪山 8 区，图标 19850。可剥取四次、断尾剥取一次，破角和破翼另有部位报酬。登记 16 种素材，编号 23260–23275。

[战斗控制器](main.c) · [任务构建](build.py) · [选招与动作](behavior.py) · [冰攻击与音效](frost.py) · [战斗测试](test_combat.js) · [冻结控制器](freeze.h) · [冻结测试](test_freeze.js)

| 形态与登记 | 物种 | 星级 | 任务号 | 素材数 |
|---|---:|---:|---:|---:|
| [凍王龍 / Toa Tesukatora](ports/mhfz-em150/port.json) | 150 | G★4 | 11915001 | 16 |

## 构建

**单 WASM 版 1.2.0** 将本控制器与另外两组怪物一起链接到 [mhfz-em140](../../shared/fz-monters/src/combat/mod.ini)。按[单包构建说明](../../shared/fz-monters/README.md)运行 `tools/package_wasm.py --test`，使用包内的 `mhfz-em140/` 和 `hunt-collections/`。合并版支持[怪物自动锁敌和补充特效](../../shared/fz-monters/docs/特效还原.md)。下文版本号、目录和后端选择只适用于[旧独立版源码](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/2da678e2325d21aeacb24764657e9e5983ad2e37/shared/fz-monters)。

从兼容库根目录使用[共享工程的组装与构建命令](../../shared/fz-monters/README.md)。三个模块共用任务、报酬、原生适配器和部分战斗代码，需要按原工程的相对路径组装后编译。运行目录为 `runtime_mods/mhfz-em150`。选择 [WASM](mod.ini) 或 [Windows x64 原生 ABI 17](windows/mod.ini) 中的一种。

[正式登记](../../mods/mhfz-em150/mod.json) · [任务、权重与实测范围](../../docs/fz-monters/README.md) · [导出工具](../../shared/fz-monters/tools/item_export/README.md)

## 六段猎人受冻动作

Windows x64 和 WASM 整合包默认包含六条轨道。安装其中一份即可。离线单人任务需要 [MHGUXX-Relink f937972f](https://github.com/a3905579045-alt/MHGUXX-Relink/commit/f937972f7d74fa47bf6d2605a903dc1b1f914beb) 或保留相同接口的版本。宿主须支持 `reaction_frames`、`reaction_tracks` 和 `RM_ACTION_REACTION_TRACK`（命令 32）。只有 ABI 17 或 `grip_tracks` 的旧宿主无法登记 0.2.0。

[导入器](hunter_tracks.py)把下层 190–195 和上层 390–395 组合为 676 帧，驱动 19 个猎人关节。13 号关节沿用 GU 原姿势。轨道号只在本控制器内有效，不占用全局动作库、额外挂钩或物品编号。宿主允许连续播放最多 960 个场景帧。

| 触发条件 | 轨道与效果 |
|---|---|
| 指定冰攻击命中、扣血并完成 GU 的受击与起身 | 190 入冻 → 191 颤抖 |
| 深冻前累计 48 次有效输入 | 192 提前挣脱 |
| 未及时挣脱 | 193 冰冻加深 → 194 深冻 → 195 恢复 |
| 指定强力冰攻击 | 194 深冻 → 195 恢复 |

普通冻结时可连按 A、B、X、Y 或改变左摇杆方向。深冻默认约 8 秒，挣扎可缩短时间。热饮阻止怒态冷气累积，直接命中仍可冻结。GU 耐寒保护可免疫这一状态。换区、再次受伤、失去目标或进入联机会中止当前反应。

已核对原服攻击行 16、20、21、23、41、43 的命中效果。55、83 只有判定映射，尚无可靠的发射时机。本版没有为这两行补写出招。

## 在组装目录核对

构建默认读取通过摘要校验的本地 `assets/toa/hunter.curves` 和 `vendor/relink/rmod_grip.py`。仅在需要与有权使用的原始 em150 MOT 交叉核对时，才需在构建前设置 `FZ_TOA_HUNTER_MOT`。该变量不会开关成品中的轨道。

```bash
python3 -B build.py
python3 -B tests/check_toa_tracks.py
node src/toa/test_combat.cjs
node src/toa/test_freeze.cjs
```

可选的 `python3 -B tests/check_toa_tracks.py --relink ../MHGUXX-Relink` 使用 Cargo 离线调用宿主 Rust 采样器，需要预先准备依赖。另有独立的男女猎人骨架导出时可加 `--reference 目录`。原始曲线和骨架导出均由本地提供。

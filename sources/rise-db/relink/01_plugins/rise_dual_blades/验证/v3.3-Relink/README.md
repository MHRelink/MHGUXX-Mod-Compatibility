# 狂化受击回归 / Berserk damage regression

在双刀源码目录编译，输出放到隔离目录。测试只模拟角色和宿主调用，不加载游戏或修改存档。

Run from the rise-db source directory with a scratch directory in `run`. The test includes the current gameplay source and supplies mock actors and host calls.

```bash
gcc -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all 验证/v3.3-Relink/berserk_test.c -lm -o "$run/berserk-test"
"$run/berserk-test"
```

- 覆盖 1/30/60 分档、同时存在两种根性标记、已消费标记、所有权变化、四倍扣血、独立异常扣血、切书、力尽及同一角色恢复体力。测试中的根性是 GU 生存标记，不表示已实现曙光毅力。
- Covers damage thresholds, both native survival flags, stale ownership, spent charges, 4× drain, independent status damage, page changes, faint and actor reuse. These flags do not implement Sunbreak Guts.

v3.4 新增配装毅力（80/72/64 体力门槛、每条命一次）、狂化优先、裂伤累积和解除、独立模式回退测试。下方为 v3.3 历史记录，不代表 v3.4 的配装模式。

The v3.4 fixture also checks planner Guts (80/72/64 HP, once per life), Berserk priority, bleed buildup and cure, and standalone fallback. The observations below predate the survival extension.

## v3.3 隔离运行记录 / Isolated game observations

Linux Wine, Windows x64 Relink, MHGU 1.4.0, quest 636. Paired with Sunbreak 2.5. No Android gameplay claim.

1. 隔离测试写入异常初始状态，由 GU 更新。蓝书狂化 2，三异常并存时从 100 降至 41。狂化扣 35、钢壳回 16、GU mode 0 合计扣 40，无怪物直击，倍率保持 1。裂伤按 GU 动作扣血，未复刻曙光的累积后受击结算。
2. 仅在诊断副本中将首次真实接触的伤害参数改为 160，观察 mode 2 结算。86 点体力当下未减，蓝书倍率升至 4，切红再切蓝回到 1。另一组从 83 点开始，扣尽后回营至 100，两个生存标记为 0。隔离角色打开 GU 192 时查询由 1 被抑制至 0。实际保护已启用根性及其并发写入只在模拟测试中验证。
3. The 160-point contact and starting status fields were controlled inputs, not naturally rolled damage. The diagnostic changes are excluded from the mod. A 100 → 41 blue sample reconciled as 35 drain, 16 healing and 40 native status damage. Native GU bleeding still applies directly during actions.

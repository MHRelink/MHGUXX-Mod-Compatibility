# 曙光操虫棍 / Sunbreak Insect Glaive · v1.0-Relink

`rise-ig` · `1.0.0` · MHGU 1.4.0 · Relink ABI 17 · Windows x64 `glaive.dll` · Android ARM64 `librise_ig.so`

[入口 / Entry](01_plugins/rise_insect_glaive/glaive.c) · [宿主 / Host](01_plugins/rise_insect_glaive/runtime.c) · [mod.ini](01_plugins/rise_insect_glaive/mod.ini) · [hooks.csv](hooks.csv) · [资源 / Assets](footprint.json) · [预留 / Plan](../../../reservations/rise-ig.json)

## 开发快照 / Development snapshot

先按[共用构建说明](../../../shared/sunbreak-weapons/BUILD.md)准备隔离工作区，并阅读[共写与冲突](../../../shared/sunbreak-weapons/REVIEW.md)。下列命令在具备本地输入的完整工作区根目录执行。

公会 W13，`RiseInsectGlaive`。注册 26 个函数和 11 个四字节虚表补丁。虚表基址 `+0x1750450`，送回精华使用 `+0x748`。`w13.arc` 改动动作和判定。私有特效表为 `effect/pel/rise_ig/core`，起始选择值 `0x4800`。偏好按角色使用 `rise_ig_a.bin` 与 `rise_ig_b.bin`。

双端库和配套差分位于 `stage/runtime_mods/rise-ig` 与 `stage/mods/RiseInsectGlaive`。复测公会训练 30241，依次检查无红 X、方向 X、A、放虫、召回、红色强化、起跳和落地。此前 Windows 60 FPS 隔离测试记录到 92/92 个平地接法、107/286 个空中接法和 72 个独立扣血窗口。最后的贴壁修订只做了受控回放。

Android ARM64 仅编译。未测联机及三个最终快照的同场组合。

```powershell
$ig = '01_plugins/rise_insect_glaive'
$r = .\00_env\work.ps1 -New igReview
python -B "$ig/ig_source.py" "$r"
if ($LASTEXITCODE) { throw 'W13 source' }
python -B "$ig/build_ig.py" "$r" --assets --trim stage --media
```

Follow the [shared setup](../../../shared/sunbreak-weapons/BUILD.md) and [conflict notes](../../../shared/sunbreak-weapons/REVIEW.md) before running these commands from the root of a fully provisioned, isolated workspace.

Guild W13 registers 26 functions and eleven four-byte vtable patches. The vtable starts at `+0x1750450` and uses `+0x748` for extract delivery. The quest ARC changes motion and hit size. The private effect table starts at `0x4800`. Keep both per-character preference files.

Use `stage/runtime_mods/rise-ig` and `stage/mods/RiseInsectGlaive` together. In Guild training 30241 exercise neutral and directional X, A, launch, recall, red extract, takeoff and landing. Earlier isolated Windows 60 FPS runs observed 92/92 ground links, 107/286 aerial links and 72 independent health-loss windows. The last wall adjustment has controlled replay coverage only.

Android ARM64 is build-only. Multiplayer and the combined final snapshots remain untested.

### v1.0-Relink

Linux 经 Wine 运行 Windows x64 Relink，任务 636 自由 AI 16 轮，二舞 15 轮，三舞降龙扣血 10 轮，正常命中落地 9 轮。手动骑乘须收刀着地靠近后新按 A。与 cb-combat 4.1、rise-sa 2.7、rise-db 2.3 正反序隔离复测。未复核本版与笛锤的三件共写，旧构建记录不适用于本版。

On Windows x64 Relink under Wine, 10 of 16 starts dealt Diving Wyvern damage after three bounces. Nine also landed normally. Sheathe on the ground and press A near a mountable monster. Tested both load orders with cb-combat 4.1, rise-sa 2.7 and rise-db 2.3. Older trio ownership results do not cover this build.

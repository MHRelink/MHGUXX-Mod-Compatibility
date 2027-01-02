# 曙光操虫棍 / Sunbreak Insect Glaive · v2.7-Relink

`rise-ig` · `2.7.0` · MHGU 1.4.0 · Relink ABI 17 · Windows x64 `glaive.dll` · Android ARM64 `librise_ig.so`

[入口 / Entry](01_plugins/rise_insect_glaive/glaive.c) · [宿主 / Host](01_plugins/rise_insect_glaive/runtime.c) · [mod.ini](01_plugins/rise_insect_glaive/mod.ini) · [hooks.csv](hooks.csv) · [资源 / Assets](footprint.json) · [预留 / Plan](../../../reservations/rise-ig.json)

## 开发快照 / Development snapshot

先按[共用构建说明](../../../shared/sunbreak-weapons/BUILD.md)准备隔离工作区，并阅读[共写与冲突](../../../shared/sunbreak-weapons/REVIEW.md)。下列命令在具备本地输入的完整工作区根目录执行。

公会 W13，`RiseInsectGlaive`。注册 26 个函数和 11 个四字节虚表补丁。虚表基址 `+0x1750450`，送回精华使用 `+0x748`。`w13.arc` 改动动作和判定。私有特效表为 `effect/pel/rise_ig/core`，起始选择值 `0x4800`。偏好按角色使用 `rise_ig_a.bin` 与 `rise_ig_b.bin`。

双端库和配套差分位于 `stage/runtime_mods/rise-ig` 与 `stage/mods/RiseInsectGlaive`。复测公会训练 30241，依次检查无红 X、方向 X、A、放虫、召回、红色强化、起跳和落地。此前 Windows 60 FPS 隔离测试记录到 92/92 个平地接法、107/286 个空中接法和 72 个独立扣血窗口。最后的贴壁修订只做了受控回放。

Android ARM64 完成构建和离线 ABI 17 验证，未测真机。未测联机。三武器范围见共写与冲突。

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

Android ARM64 was built and tested offline against ABI 17. No device run. Multiplayer remains untested. See the shared review for the trio trials.

### v2.7-Relink

本次同步本地 v2.6 已有的虫群、丝线和翔虫绘制源码，沿用 26 个入口与 11 处补丁。v2.7 只调整共用镜头前后两处转发。游戏内动作代码及差分资源沿用 v2.6，离线 ABI 17 对照两个版本初始化后的 ARM 镜像一致。使用最新的 W12 昆虫渲染器和本地特效工具生成素材。库内不含游戏资源或生成表。

This snapshot includes the pre-existing v2.6 swarm, silk and Wirebug code. The v2.7 change only guards the two shared camera continuations. The 26 hooks and 11 patches remain unchanged. The ARM images matched in an offline ABI 17 initialization test. Use the W12 renderer and local effect tools to generate assets.

### v1.0-Relink · 历史 / Historical

Linux 经 Wine 运行 Windows x64 Relink，任务 636 自由 AI 16 轮，二舞 15 轮，三舞降龙扣血 10 轮，正常命中落地 9 轮。手动骑乘须收刀着地靠近后新按 A。与 cb-combat 4.1、rise-sa 2.7、rise-db 2.3 正反序隔离复测。未复核本版与笛锤的三件共写，旧构建记录不适用于本版。

On Windows x64 Relink under Wine, 10 of 16 starts dealt Diving Wyvern damage after three bounces. Nine also landed normally. Sheathe on the ground and press A near a mountable monster. Tested both load orders with cb-combat 4.1, rise-sa 2.7 and rise-db 2.3. Older trio ownership results do not cover this build.

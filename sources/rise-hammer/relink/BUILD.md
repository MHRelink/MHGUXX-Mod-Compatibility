# 曙光大锤 / Sunbreak Hammer · v1.0-Relink

`rise-hammer` · `1.0` · MHGU 1.4.0 · Relink ABI 17 · Windows x64 `hammer.dll` · Android ARM64 `librise_hammer.so`

[入口 / Entry](01_plugins/rise_hammer/runtime/entry.c) · [宿主 / Host](01_plugins/rise_hammer/runtime/runtime.c) · [mod.ini](01_plugins/rise_hammer/runtime/mod.ini) · [hooks.csv](hooks.csv) · [资源 / Assets](footprint.json) · [预留 / Plan](../../../reservations/rise-hammer.json)

## 开发快照 / Development snapshot

先按[共用构建说明](../../../shared/sunbreak-weapons/BUILD.md)准备隔离工作区，并阅读[共写与冲突](../../../shared/sunbreak-weapons/REVIEW.md)。下列命令在具备本地输入的完整工作区根目录执行。

公会 W02，`RiseHammer`。[主逻辑](01_plugins/rise_hammer/hammer.c)由 `runtime/entry.c` 引入。使用独立 Relink 宿主，移出旧版程序和 NRO 后测试。正式登记仍为 [0.8.9](../../../mods/rise-hammer/mod.json)。[旧底包](../README.md)仅供历史对照。

[与崛起大剑 4.18.0 的混装实测 / Great Sword load-order tests](../../../docs/hammer-09-gs-418.md) 使用 v0.9 Windows DLL `7cfe8078…`。它与[三武器联测构建](../../../shared/sunbreak-weapons/ownership-builds.json)的哈希不同，请按构建核对结论。

新源码有 25 个函数和 8 个四字节虚表补丁，虚表基址 `+0x174ac20`。比 0.8.9 新增 7 个函数和 `+0x5b0` 槽，`w02.arc` 新增判定成员。私有特效表 `effect/pel/pl/rise_hm` 的局部选择值为 `0x4700–0x4721`。原角色偏好 `rise_hammer_a.bin` 与 `rise_hammer_b.bin` 保持不变。

使用 `runtime_mods/rise-hammer` 和 `dist/RiseHammer`，后者在隔离副本中置于 `mods/RiseHammer`。公会训练 30217 复测前滚转虫技、松开蓄力、切书、命中和退出。此前 Windows 60 FPS 隔离测试记录 113/113 个攻击派生选择，普通输入确认 79/81 个动作、105/108 个窗口实碰。其余三个窗口仅有诊断入口证据。

v1.0 沿用原有动作与资源，镜头 +0x21a90、+0x22350 只在未实际转发时补调下游。Linux 经 Wine 运行 Windows x64，分别混装笛锤两件与笛锤棍三件，操虫棍为本地 2.7.0。Android ARM64 完成构建和离线 ABI 17 验证，未测真机，联机未测。

```powershell
$hm = '01_plugins/rise_hammer'
$r = .\00_env\work.ps1 -New hmReview
python -B "$hm/source.py" "$r"
if ($LASTEXITCODE) { throw 'W02 source' }
python -B "$hm/build.py" "$r" --assets
if ($LASTEXITCODE) { throw 'W02 assets' }
python -B "$hm/runtime/build.py" "$r"
if ($LASTEXITCODE) { throw 'W02 runtime' }
python -B .tools/arcBarber-1.3/arctool.py trim 04_assets/MHGU_romfs/romfs "$r/RiseHammer" --out "$r/dist/RiseHammer" --flat
```

Follow the [shared setup](../../../shared/sunbreak-weapons/BUILD.md) and [conflict notes](../../../shared/sunbreak-weapons/REVIEW.md) before running these commands from the root of a fully provisioned, isolated workspace.

Guild W02 uses the [Hammer logic](01_plugins/rise_hammer/hammer.c) through `runtime/entry.c` and a standalone Relink host. Remove the old program and NRO from the isolated setup. The [0.8.9 release record](../../../mods/rise-hammer/mod.json) and [legacy base](../README.md) remain available. Preserve both preference files.

There are 25 functions and eight four-byte patches at vtable base `+0x174ac20`. The delta adds seven functions, slot `+0x5b0` and the W02 hit-size member. Use `runtime_mods/rise-hammer` with `dist/RiseHammer` under `mods/RiseHammer`. In Guild training 30217 retest roll into Silkbind, charge release, scroll swap, contact and exit. Earlier isolated Windows 60 FPS tests selected 113/113 expected attack branches. Ordinary inputs confirmed contact for 79/81 actions and 105/108 windows. Three windows were reached only through diagnostics.

Version 1.0 preserves the existing actions and assets. Both camera hooks resume a missed continuation exactly once. Windows x64 under Wine covered both the HH and Hammer pair and the trio with IG 2.7.0. Android ARM64 was built and tested offline against ABI 17. No device run. Multiplayer is untested.

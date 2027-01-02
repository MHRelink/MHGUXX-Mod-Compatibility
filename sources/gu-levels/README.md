# gu-levels · 秘传珠与分级装饰品

[分级装饰品 0.10.0-test.4](newtype/README.md) 在本地使用 GU 1.4.0 和已导出的等级制资源构建。它与下列版本共用运行 ID，一次只能启用一份。正式兼容登记仍为 0.9.28。测试版的新增占用见[开发预留](../../reservations/gu-levels.json)。

The [graded equipment test build](newtype/README.md) shares the existing ID. The released variants and optional Sunbreak build still use their original commands below.

## 0.9.28 独立版维护工程

后续在这里修改模组本体。默认构建两个独立版，均允许免素材。每次只启用一个版本，运行 ID 均为 `gu-levels`。适用于 GU 1.4.0 和支持 1 MiB 内容登记的 Relink。

| 独立版 | 源码 | 初始化与物品登记 | 免素材相关回调 | 清单 |
|---|---|---|---|---|
| 点数制 | [points-free](points-free/) | [registry.wat](points-free/registry.wat) | [shop.wat](points-free/shop.wat) | [mod.ini](points-free/mod.ini) |
| 等级制 | [levels-free](levels-free/) | [registry.wat](levels-free/registry.wat) | [shop.wat](levels-free/shop.wat) | [mod.ini](levels-free/mod.ini) |

**工程来源**　从作者提供的两个 0.9.28 独立版 `points.wasm` 整理出 WebAssembly 文本汇编（WAT）。未找到当时的 C 和 ARM 汇编工程。保留了模块的导入、导出、函数体和数据段，无法还原原始注释、宏或全部内部符号。目录划分和内部编号用于现在的维护。游戏资源、玩家存档和编译产物均留在本地。原包的 MIT 声明见 [LICENSE](LICENSE)，木兰宽松许可证见[仓库根目录](../../LICENSE)。

## 边境珠子资料

[本地导入和筛选工具](frontier-jewels/README.md) 分开维护猎人装饰珠、猎人纽扣扩展槽和随从猫扩展槽。原服数据留在本地，GU 物品编号、技能和自定义配方待定。该工具独立于下面的构建步骤，两个 0.9.28 安装包保持原样。

## 编译本体

使用 Python 3.10+ 标准库和 WABT 的 `wat2wasm`、`wasm-validate`。本次验证使用 WABT 1.0.36。将两个程序放在 PATH 中。在仓库根目录执行，输出目录须为新目录，放在源码树之外。编译两个 WASM 无需游戏资源、旧版 WASM 或 SDK。

```sh
python3 -B sources/gu-levels/build.py --out ../gu-levels-build
python3 -B sources/gu-levels/test_build.py
```

Windows 下用 `py -3 -B sources/gu-levels/build.py --out ../gu-levels-build`。PC 和 Android 共用这两个版本的 WASM。只编其中一版时加 `--variant points-free` 或 `--variant levels-free`。从本目录执行时省略 `sources/gu-levels/` 前缀。

每个版本目录输出合并后的 `points.wat`、编译得到的 `points.wasm` 和 `mod.ini`。输出根目录的 `SHA256SUMS.txt` 可用 `sha256sum -c SHA256SUMS.txt` 校验。仅这三个文件不足以安装完整模组。

## 修改本体

编辑对应目录中的 WAT 片段。[build.py](build.py) 按 `SECTIONS` 的顺序组合函数，两个版本共用 [rm.wat](rm.wat) 中的类型、导入和 [exports.wat](exports.wat) 中的内存、栈、导出。完整模块的入口是 `$rmod_init`，两个版本均有 204 个本地函数、88 个导出函数。按导出名搜索可找到具体实现。两个版本的数据地址存在差别，修改公共行为时分别核对两份代码。

| 文件 | 维护入口 |
|---|---|
| `registry.wat` | `$rmod_init`、`$registry`、猫饭效果 |
| `frame.wat`、`skills.wat` | 帧事件、技能果实、技能合并 |
| `combat.wat`、`weapons.wat` | 攻击、伤害、防御、斩味、弓与弹药 |
| `shop.wat`、`craft.wat` | 商店、`$weapon_order`、`$weapon_spend`、`$weapon_balance`、`$craft` |
| `sigils.wat`、`menu.wat` | 纹章、命中、工房和装备界面 |
| `save.wat` | 箱袋读写、`$save_state` |
| `data.wat` | 常量、字符串和内嵌数据。注释给出原版每行首字节的线性内存地址。改变长度时需核对后续地址和引用 |

修改代码或清单后使用开发模式。下面只编点数制。

```sh
python3 -B sources/gu-levels/build.py --dev --variant points-free --out ../gu-levels-dev
```

默认模式先用 [release.json](release.json) 核对紧凑编码的 WASM 和清单。原版工具链为部分 LEB128 整数保留了额外字节。每版的 `layout.json` 按函数顺序记录三元组 `[紧凑函数体内偏移, 补充字节数, 扩展值]`。构建器恢复这些编码宽度并核对原版 WASM 的 SHA-256。开发模式直接使用新编译的紧凑编码，跳过旧偏移和版本摘要。两种模式均运行 `wasm-validate`。发布新版本时同步维护版本号、资源和对应登记。

## 生成两个独立安装包

准备本地授权的 0.9.28 **允许免素材**发行 ZIP，文件名和摘要见 [release.json](release.json)。首次可从发行目录读取并导出资源。

```sh
python3 -B sources/gu-levels/build.py --assets ../gu-levels-0.9.28-release --export-assets --out ../gu-levels-first
python3 -B sources/gu-levels/build.py --assets ../gu-levels-first/assets --out ../gu-levels-rebuilt
```

第一条将每版的 39 个资源与说明文件导出到 `assets/<版本>/`，跳过旧的 `points.wasm` 和 `mod.ini`。从第二条开始可只用该资源目录。若要调整配方或文本，可在本地资源副本中修改相关文件并加 `--dev`。资源目录优先于同目录下的 ZIP。请把游戏资源保存在仓库外。

`packages/` 中每个包的 41 个文件按 [members.json](members.json) 排列。打包后逐项回读核对。不同压缩库可能产生不同的 ZIP 字节，脚本会报告差异。开发包的文件名带 `-dev`，其清单和说明由维护者按变更更新。

## 本次验证

两版均从上述文本编译，WASM 和完整 ZIP 分别与各自 0.9.28 发行文件逐字节一致。单独启用 `gu-levels`，在 Linux Relink/WAMR 宿主中模拟游戏内存、物品表和平台接口，检查初始化、物品批次、回调、防御和退出还原。未使用玩家存档，未在 Windows 或 Android 实机验证。

| 独立版 | 物品 | 回调 | 托管补丁 | 宿主检查 | 失败 |
|---|---:|---:|---:|---:|---:|
| 点数制允许免素材 | 684 | 78 | 324 | 2,289 | 0 |
| 等级制允许免素材 | 684 | 78 | 337 | 2,302 | 0 |

升级时请先备份模组和全部存档。旧编号不会自动迁移，详见[安装和回退说明](../../docs/gu-levels-0.9.28.md)。

## English

This is the editable WAT maintenance project for the two standalone gu-levels 0.9.28 builds with the material waiver. The original C sources were unavailable. Both modules build from text alone using Python 3.10+ and WABT. Use `--dev` for edits. Supply local resources with `--assets` only when building the two install ZIPs. Install one variant at a time.

## 曙光配装联动 / Sunbreak integration

可选 v1.0-Relink 构建沿用 `gu-levels` ID。原有的 `build.py` 和原版复现校验保持不变。使用 WABT 和 Python 3.10+ 在本目录执行以下命令。

The optional v1.0-Relink build keeps the same module ID. Run from this directory with WABT and Python 3.10+.

```sh
python -B test_build.py
python -B test_linked.py
python -B linked.py ../linked-output --variant points-free
```

将输出中的 `points.wasm` 和 `mod.ini` 放到同版点数制免素材的独立暂存副本 `runtime_mods/gu-levels/`，保留原包资源及许可。不要把 WAT 或本地游戏资源提交到仓库。只启用一个同 ID 模块。回退时关闭游戏并恢复原配套目录。

Replace both the WASM and manifest in a staged copy of the matching points edition. Keep the original resources and licenses. Only one build per ID can be active. Restore the original folder to roll back.

- 曙光核心 v1.9 在本地双刀拥有任务配装时通过 RM 发布 `sunbreak.db.owner.v1`。WASM 在 frame 回调中检查提供方与标记。生效时让出技能和命中加成，AROUND 调用下一处理者，保留原帧逻辑、村内工房、内容登记与存档回调。切换在下一帧生效。仅测试单人，多个实例应分开数据目录。
- Sunbreak Core v1.9 owns the shared marker for the active local Dual Blades loadout. The frame callback samples it only if the provider is loaded. Combat wrappers then pass through, explicitly continuing AROUND chains. Registry, inventory, crafting and save handlers remain intact. Use a separate data root per running instance.
- Windows x64（Linux/Wine）实测点数制免素材双龙 20 点。等级制只编译验证，Android 与联机未实测。The points edition was exercised under Wine. Levels edition was compiled only. No Android or multiplayer gameplay test.

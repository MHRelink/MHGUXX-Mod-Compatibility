# 源码目录 / Source catalog

[让 AI 关联源码 / Link sources with AI](../docs/ai-registration.md#source) · [查看登记状态 / Inspect registration](../docs/ai-registration.md#plan)

在 [团队指南](../docs/team.md#source) 中选择上传授权源码或只登记外部入口。每个运行模块只有一处开发源码。`python tools/team.py list` 显示全部入口，`python tools/team.py list ID` 同时显示构建说明、登记和预留。

Choose an [authorized import or external pointer](../docs/team.md#source). Keep one working source for each runtime ID. Use `python tools/team.py list` for all locations or `python tools/team.py list ID` for the build guide, registration and plan.

## 秘传珠与边境极之型 / Gu-levels and Frontier

| 模块 / Module | 本体源码 / Source | 构建 / Build |
|---|---|---|
| [gu-levels 0.9.28](gu-levels/) | [点数制](gu-levels/points-free/) · [等级制](gu-levels/levels-free/) · 两版均独立且允许免素材 / Two standalone WAT variants with material waiver | [复编与开发 / Guide](gu-levels/README.md) |
| [frontier-five 2.0.1](frontier-five/) | [边境极之型 11 风格 / 11 styles](frontier-five/main.c) | [复编 / Guide](frontier-five/REBUILD.md) |

## Daozaa · 外部源码 / External sources

[五个 Relink 模块的公开入口、版本差异与同址复核 / Public sources and registration limits](../docs/daozaa.md)

## slamacraft · 外部源码 / External sources

[崛起弓箭、崛起大剑、黑伤·炽刃的源码入口、版本差异和共享位置 / Weapon sources and shared sites](../docs/slamacraft.md)

## 艾欧迪奥 / MHRelink项目组 · 爆速斧 / Accel Axe

| 模块 / Module | 版本 / Version | 源码 / Source | 构建 / Build |
|---|---|---|---|
| [`accel-axe-official`](accel-axe-official/) | [0.13.9](../mods/accel-axe-official/mod.json) | [Runtime Mods Lua](accel-axe-official/runtime/main.lua) · [前景能量槽](accel-axe-official/runtime/gauge.lua) | [构建与验证 / Guide](accel-axe-official/BUILD.md) |

0.13.9 源码采用 MIT 许可，包含运行时 Lua、内容清单、手册文本、工具和许可声明。游戏资源、二进制、原始日志、截图和安装包不在本仓库；组装与验证所需的资源需从作者的 0.13.9 发布包按 [BUILD.md](accel-axe-official/BUILD.md) 补齐。

The 0.13.9 source is MIT-licensed and contains the runtime Lua, content manifest, manual data, tools and notices. Game assets, binaries, raw logs, captures and release packages are excluded; supply the external resources from the author's 0.13.9 release as described in [BUILD.md](accel-axe-official/BUILD.md).

## Akumi-xu · 当前正式版 / Current releases

**21 个项目在本仓库共同维护，7 个移植项目由 Monster-Ports 团队维护。** 选择模块 ID 浏览项目，点击源码名称查看实现。团队成员从本仓库最新主分支创建工作分支，直接修改 `sources/<id>/` 下的代码，提交 PR 并按[团队流程](../docs/team.md#review)检查。个人仓库保留历史和发布入口，正式交付时再同步。这里的源码修改不会自动改变个人仓库或已发布的安装包。

**21 projects are maintained here and 7 in Monster-Ports.** Select an ID to browse the project or a source name to open its implementation. For in-tree code, branch from this repository’s current main, edit `sources/<id>/` and open a PR following the [team workflow](../docs/team.md#review). Personal repositories retain their history and releases. Sync them at release time. Edits here do not automatically update those repositories or published packages.

### 团队可直接修改 / Edit here

使用各模块的构建说明准备 SDK、工具链和私有输入。导入记录指向初次收录的版本，日常修改请以本仓库为准。

Follow the project guides for SDKs, toolchains and local inputs. Import links record the initial snapshot. Use the files here for ongoing development.

| 模块 / ID | 版本 / Version | 源码 / Code | 构建 / Build | 来源 / Origin |
|---|---|---|---|---|
| [`asong-hp`](asong-hp/) | [1.0.0](../mods/asong-hp/mod.json) | [怪物血条](asong-hp/hp.c) | [说明 / Guide](asong-hp/BUILD.md) | MIT |
| [`bow-spread`](bow-spread/) | [1.0.0](../mods/bow-spread/mod.json) | [MHGU 弓散射角度](bow-spread/relink/01_plugins/bow_spread/src/lib.rs) | [说明 / Guide](bow-spread/relink/BUILD.md) | [d7eb1be](https://github.com/Akumi-xu/MHGU-Bow-Spread/tree/d7eb1beb4de3cb31ddad935f8296f64b69924768) |
| [`cb-combat`](cb-combat/) | [4.1](../mods/cb-combat/mod.json) | [凌光盾斧](cb-combat/recomp/01_plugins/rise_charge_blade/style.c) | [说明 / Guide](cb-combat/recomp/BUILD.md) | [47005c5](https://github.com/Akumi-xu/MHGU-Rise-Style-Charge-Blade/tree/47005c5b996348ab4bd6d99159d5e1b4cd4ff038) |
| [`free-transmog`](free-transmog/) | [2.1](../mods/free-transmog/mod.json) | [自由幻化](free-transmog/relink/01_plugins/free_transmog/src/lib.rs) | [说明 / Guide](free-transmog/relink/BUILD.md) | [808ac8a](https://github.com/Akumi-xu/MHGU-Free-Transmog/tree/808ac8a631c3a3cfe60a14ece600aa852487cfb2) |
| [`guild-medal`](guild-medal/) | [1.2.1](../mods/guild-medal/mod.json) | [公会奖章 · 救世的猎人](guild-medal/relink/01_plugins/guild_medal/medal.c) | [说明 / Guide](guild-medal/relink/BUILD.md) | [d1d75cd](https://github.com/Akumi-xu/MHGU-Saviors-Guild-Crystal/tree/d1d75cd552e6d3ef012a0234bca21883ab40886a) |
| [`monster-corpses`](monster-corpses/) | [0.4.0](../mods/monster-corpses/mod.json) | [怪物尸体保留](monster-corpses/relink/01_plugins/monster_corpses/src/lib.rs) | [说明 / Guide](monster-corpses/relink/BUILD.md) | [865dba4](https://github.com/Akumi-xu/MHGU-Monster-Corpses/tree/865dba471e95af164de730858439f38d5b5b18c9) |
| [`monster-hide`](monster-hide/) | [0.3](../mods/monster-hide/mod.json) | [怪物显隐](monster-hide/relink/01_plugins/monster_hide/src/lib.rs) | [说明 / Guide](monster-hide/relink/BUILD.md) | [ad4b45c](https://github.com/Akumi-xu/MHGU-Monster-Hide/tree/ad4b45cd804d38bbf5b60364ef453585e5bbb4ab) |
| [`monster-teleport`](monster-teleport/) | [0.3](../mods/monster-teleport/mod.json) | [大怪区域传送](monster-teleport/relink/01_plugins/monster_teleport/src/lib.rs) | [说明 / Guide](monster-teleport/relink/BUILD.md) | [6be139f](https://github.com/Akumi-xu/MHGU-Monster-Teleport/tree/6be139fe585f7562a8e895eddbedb5126c4ec7c6) |
| [`native-menu`](native-menu/) | [0.5.4](../mods/native-menu/mod.json) | [原版菜单 MOD 开关](native-menu/relink/01_plugins/native_mod_menu/src/menu.c) | [说明 / Guide](native-menu/relink/BUILD.md) | [a332958](https://github.com/Akumi-xu/MHGU-Native-Mod-Menu/tree/a332958b05c666e2542a3cf16a6279f72a16cc0f) |
| [`no-area-move`](no-area-move/) | [0.1.0](../mods/no-area-move/mod.json) | [无边缘传送](no-area-move/relink/01_plugins/no_area_move/src/lib.rs) | [说明 / Guide](no-area-move/relink/BUILD.md) | [9ed7988](https://github.com/Akumi-xu/MHGU-No-Area-Move/tree/9ed7988e10ceaf892aa81d6c246dcfc023bf33d0) |
| [`palico-no-aggro`](palico-no-aggro/) | [0.2](../mods/palico-no-aggro/mod.json) | [随从猫无仇恨](palico-no-aggro/relink/01_plugins/palico_no_aggro/src/lib.rs) | [说明 / Guide](palico-no-aggro/relink/BUILD.md) | [91cd8e0](https://github.com/Akumi-xu/MHGU-Palico-No-Aggro/tree/91cd8e0659168ee7f8a42e46bf1feabc74840471) |
| [`progressive-sharpen`](progressive-sharpen/) | [0.4](../mods/progressive-sharpen/mod.json) | [逐次磨刀与翻滚取消](progressive-sharpen/relink/01_plugins/progressive_sharpen/src/lib.rs) | [说明 / Guide](progressive-sharpen/relink/BUILD.md) | [c656e4f](https://github.com/Akumi-xu/MHGU-Progressive-Sharpen/tree/c656e4f21c64df9ce8a955c6e84f6a203c5591f0) |
| [`quest-batch-clear`](quest-batch-clear/) | [1.1.0](../mods/quest-batch-clear/mod.json) | [任务柜台批量完成](quest-batch-clear/relink/01_plugins/quest_batch_clear/counter.c) | [说明 / Guide](quest-batch-clear/relink/BUILD.md) | [4135c16](https://github.com/Akumi-xu/MHGU-Quest-Batch-Clear/tree/4135c16e324af9aa74a10bbd48875ddad6396291) |
| [`quest-slowmo`](quest-slowmo/) | [0.1.6](../mods/quest-slowmo/mod.json) | [任务完成慢镜头](quest-slowmo/relink/01_plugins/_shared/runtime_batch/runtime.c) | [说明 / Guide](quest-slowmo/relink/BUILD.md) | [7f32e77](https://github.com/Akumi-xu/MHGU-Quest-Slowmo/tree/7f32e776299a7c532729d76b64de9d5e60d2b729) |
| [`rise-db`](rise-db/) | [2.2.0](../mods/rise-db/mod.json) | [曙光双刀](rise-db/relink/01_plugins/rise_dual_blades/dual.c) | [说明 / Guide](rise-db/relink/BUILD.md) | [29b8f8f](https://github.com/Akumi-xu/MHGU-Sunbreak-Dual-Blades/tree/29b8f8f136da9bc4d7114788ce02494332ac1b18) |
| [`rise-hammer`](rise-hammer/) | [0.8.9](../mods/rise-hammer/mod.json) | [曙光大锤](rise-hammer/01_plugins/rise_hammer/hammer.c) | [说明 / Guide](rise-hammer/README.md) | [019fd88](https://github.com/Akumi-xu/MHGU-Rise-Style-Hammer/tree/019fd88498563800f9e79ebf65f639f9d5bfb0ae) |
| [`rise-ls`](rise-ls/) | [3.8](../mods/rise-ls/mod.json) | [崛起风格太刀](rise-ls/relink/01_plugins/mhw_ls_rebuild/runtime/entry.c) | [说明 / Guide](rise-ls/relink/BUILD.md) | [e95adb7](https://github.com/Akumi-xu/MHRS-Style-Long-Sword-for-MHGU-Recomp/tree/e95adb797d74d6c00d4d899425a090850b02c9c4) |
| [`rise-mobile-medicine`](rise-mobile-medicine/) | [2.2](../mods/rise-mobile-medicine/mod.json) | [崛起移动用药](rise-mobile-medicine/relink/01_plugins/rise_mobile_medicine/mobile_medicine.c) | [说明 / Guide](rise-mobile-medicine/relink/BUILD.md) | [8f73f6e](https://github.com/Akumi-xu/MHGU-Rise-Mobile-Medicine/tree/8f73f6e1e1a166dcc90b452f9ac7c9196591cab9) |
| [`rise-sa`](rise-sa/) | [2.7.0](../mods/rise-sa/mod.json) | [崛起风格斩斧](rise-sa/relink/01_plugins/rise_switch_axe/runtime/entry.c) | [说明 / Guide](rise-sa/relink/BUILD.md) | [ea9de69](https://github.com/Akumi-xu/MHGU-Rise-Style-Switch-Axe/tree/ea9de69cb5bca64fd67b85e3d062fb2b9f0af221) |
| [`rise-sharpness`](rise-sharpness/) | [1.1.2](../mods/rise-sharpness/mod.json) | [崛起原生斩味条](rise-sharpness/relink/01_plugins/sharpness_hud/runtime/sharp.c) | [说明 / Guide](rise-sharpness/relink/BUILD.md) | [037df17](https://github.com/Akumi-xu/MHGU-Rise-Sharpness-HUD/tree/037df173d96ce110f9db862b5cd50fd0b4182e14) |
| [`three-palicos`](three-palicos/) | [0.4.2](../mods/three-palicos/mod.json) | [三只随从猫](three-palicos/relink/01_plugins/three_palicos/src/lib.rs) | [说明 / Guide](three-palicos/relink/BUILD.md) | [baf7fd6](https://github.com/Akumi-xu/MHGU-Three-Palicos/tree/baf7fd638e8a77e74f232d8df54a2bd682a9a309) |

### 曙光武器开发源码 / Sunbreak development sources

下表列出当前 Relink 开发入口。正式登记见上表。三项仍有[共写阻断](../shared/sunbreak-weapons/REVIEW.md)，请先[准备源码](../shared/sunbreak-weapons/BUILD.md)。

These Relink development snapshots have [overlapping writes](../shared/sunbreak-weapons/REVIEW.md). See [source setup](../shared/sunbreak-weapons/BUILD.md) before building.

| 模块 / ID | 开发版本 / Development | 入口 / Entry | 构建 / Build |
|---|---|---|---|
| [rise-hammer](../reservations/rise-hammer.json) | 0.9-Relink | [曙光大锤](rise-hammer/relink/01_plugins/rise_hammer/runtime/entry.c) | [Guide](rise-hammer/relink/BUILD.md) |
| [rise-hh](../reservations/rise-hh.json) | 0.1-Relink | [曙光狩猎笛](rise-hh/relink/01_plugins/rise_hunting_horn/horn.c) | [Guide](rise-hh/relink/BUILD.md) |
| [rise-ig](../reservations/rise-ig.json) | 0.1-Relink | [曙光操虫棍](rise-ig/relink/01_plugins/rise_insect_glaive/glaive.c) | [Guide](rise-ig/relink/BUILD.md) |

### Monster-Ports · 原仓库维护 / Maintained upstream

| 模块 / ID | 版本 / Version | 源码 / Code | 构建 / Build | 来源 / Origin |
|---|---|---|---|---|
| [`anjanath-lab`](anjanath-lab/) | [1.1.0](../mods/anjanath-lab/mod.json) | [冰原蛮颚龙](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/ports/anjanath-lab/native/anjanath.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |
| [`azure-rathalos`](azure-rathalos/) | [0.4.0](../mods/azure-rathalos/mod.json) | [4G 苍火龙](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/ports/azure-rathalos/native.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |
| [`hunt-collections`](hunt-collections/) | [1.3.0](../mods/hunt-collections/mod.json) | [怪猎任务合集](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/menu/collections.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |
| [`molten-tigrex`](molten-tigrex/) | [0.4.0](../mods/molten-tigrex/mod.json) | [4G 大轰龙](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/ports/molten-tigrex/native.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |
| [`pink-rathian`](pink-rathian/) | [0.4.0](../mods/pink-rathian/mod.json) | [4G 樱火龙](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/ports/pink-rathian/native.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |
| [`stygian-zinogre`](stygian-zinogre/) | [0.8.0](../mods/stygian-zinogre/mod.json) | [狱狼龙](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/ports/stygian-zinogre/native.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |
| [`sunbreak-lunagaron`](sunbreak-lunagaron/) | [0.7.0](../mods/sunbreak-lunagaron/mod.json) | [曙光冰狼龙](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/ports/sunbreak-lunagaron/luna.c) | [说明 / Guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9/BUILD.md) | [8866a48](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/8866a482ff7caa4cdd646ec5e7719e86bfcc15b9) |

### 版本说明 / Version notes

- `asong-hp` 的 [Relink 源码](asong-hp/) 在本仓库维护，保留上游 MIT 许可。`quest-slowmo` 通过运行适配层连接项目目录中的 [0.1.6 逻辑](quest-slowmo/src/lib.rs)。
- `rise-hammer` 收录 0.8.9 已公开的武器逻辑和构建说明。该提交不包含完整的 Relink 原生桥接。0.9 的 [Relink 原生桥接](rise-hammer/relink/01_plugins/rise_hammer/runtime/runtime.c) 单独存放在开发目录。
- `free-transmog` 2.1 的 36 项登记和 84 个可选模型路径与先前清单一致，已据 Windows 混装记录更新证据。尚未逐条核实 ARC 内部成员。

The [asong-hp source](asong-hp/) is maintained here with upstream MIT notices. Quest Slow Motion uses [its 0.1.6 gameplay code](quest-slowmo/src/lib.rs) and a Relink adapter. The published 0.8.9 Hammer source covers weapon logic and build notes. Its complete native Relink adapter is unavailable in that revision. The [0.9 native adapter](rise-hammer/relink/01_plugins/rise_hammer/runtime/runtime.c) is in the development tree. Free Transmog 2.1 retains all 36 registrations and 84 optional model paths in the prior record. Windows mixed-mod evidence was updated. ARC members remain unverified.

## 边境六项任务 / Frontier hunts

[任务与登记补丁](../docs/fz-monters/README.md) · [共享构建说明](../shared/fz-monters/README.md) · [GU 稀有度与权重](../shared/fz-monters/src/shared/gu_balance.py)

**[mhfz-em140 1.2.0](../mods/mhfz-em140/mod.json)** 使用[一个 WASM 入口](../shared/fz-monters/src/combat/main.c)链接下表三个控制器，支持[怪物自动锁敌和补充特效](../shared/fz-monters/docs/特效还原.md)，随包附带独立酒馆。与现有武器包共用司银龙素材。安装前移出旧版目录。

The [single-WASM build](../shared/fz-monters/tools/package_wasm.py) provides all six hunts under `mhfz-em140`. The following table lists the original component versions.

| 运行模块 / Module | 版本 / Version | 形态 / Forms | 源码 / Source |
|---|---|---|---|
| [hypnoc-forest](hypnoc-forest/) | [0.4.0](../mods/hypnoc-forest/mod.json) | 眠鸟、苍眠鸟、苍白眠鸟 / Hypnocatrice trio | [控制器](hypnoc-forest/main.c) · [任务](hypnoc-forest/build.py) |
| [mhfz-em140](mhfz-em140/) | [0.8.0](../mods/mhfz-em140/mod.json) | 司银龙与辿异种 / Harudomerugu and Zenith | [控制器](mhfz-em140/main.c) · [任务](mhfz-em140/build.py) |
| [mhfz-em150](mhfz-em150/) | [0.2.0](../mods/mhfz-em150/mod.json) | 凍王龍 / Toa Tesukatora | [控制器](mhfz-em150/main.c) · [任务](mhfz-em150/build.py) |

Each standalone component has a WASM build and a Windows x64 ABI 17 build. Use one per installation. Both builds of [mhfz-em150](mhfz-em150/) include six solo hunter reactions. They need a Relink host with `reaction_tracks` and action 32. The source tree contains no client dumps, game assets or packaged mods.

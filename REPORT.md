# MOD 兼容检查 / Compatibility report

原包检查 / Base releases · [补丁方案 / Patches](docs/fixes.md) · [补丁后报告 / Patched report](PATCHED.md)

自制 28 · RM-API 10 · 合计 38 个 Runtime MOD。共 1418 条入口和补丁记录，401 条资源路径。

**4 组需要处理，共 394 条阻断规则命中，其中 391 条未登记。** 另有 810 条复核提示、4 条分范围共享记录。

阻断项包含保守拦截，并非每项都在当前版本复现了故障。未报冲突的组合也可能未经实测。

Blockers include reserved ranges. Review-only overlaps and missing observations do not establish compatibility.

## 需要处理 / Blockers

| 模块和版本 | 规则 | 位置或编号 | 依据 | 建议 |
|---|---|---|---|---|
| frontier-five 1.2.0 + rise-hammer 0.8.9 | arc-entry | arc/player/quest/w02.arc#player/mot/w02/w02 | 极之型 ARC 差异与曙光大锤构建源码均改写同一个动作条目。静态证据。 | 使用 tools/hammer 生成 51002 私有动作库补丁。 |
| anjanath-lab 1.1.0 + dianshu-rm 3.1.0 | declared | manifest | declared incompatibility | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | declared | manifest | declared incompatibility | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | file | table/decodata.deco | same loose resource path | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | file | table/itemdata.itm | same loose resource path | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | file | table/itempredata.itp | same loose resource path | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | file | table/skilldata.skd | same loose resource path | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | file | table/skilltypedata.skt | same loose resource path | 新增 / New |
| anjanath-lab 1.1.0 + dianshu-rm 3.1.0 | id | item:3180-3187 | duplicate ID ownership | 新增 / New |
| anjanath-lab 1.1.0 + gu-levels 0.9.21 | id | item:3180-3187 | 蛮颚龙 8 个素材号落入秘传珠 2991–3500 目录区间。 | 原包勿同开。使用 tools/items 修复，旧存档不自动迁移。 |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:2991 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:2996 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3001 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3006 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3011 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3016 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3021 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3026 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3031 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3036 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3041 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3046 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3051 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3056 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3061 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3066 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3071 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3076 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3081 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3121 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3126 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3131 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3136 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3141 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3146 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3151 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3156 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3161 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3166 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3171-3172 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3174-3175 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3177-3178 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3180-3181 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3183-3184 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | forge_recipe:3186-3187 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | item:16000 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | item:16101-16131 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | item:16201-16235 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | item:2991-3187 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | shop_recipe:16201-16234 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | trait:328-338 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | id | trait:340-643 | duplicate ID ownership | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x11b76c4..+0x11b7703 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x11b7704..+0x11b7743 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x11b7744..+0x11b7747 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x11b7b40..+0x11b7b57 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x11b8398..+0x11b83d7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x11b83d8..+0x11b83e7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x1450b0..+0x1450b3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x1450c8..+0x1450cb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x145228..+0x14522b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x145240..+0x145243 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x1467dc..+0x1467e3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x14686c..+0x146873 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x16b2b0..+0x16b2ef | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x16b2f0..+0x16b32f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x16b330..+0x16b36f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x16b370..+0x16b3af | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x16b3b0..+0x16b3b7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x177470..+0x177473 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x177cf4..+0x177cf7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x177d18..+0x177d1b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x177d6c..+0x177d6f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x178914..+0x178917 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x17892c..+0x17892f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x178a5c..+0x178a6b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x178aa0..+0x178aa3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x179378..+0x17937b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x18e8b0..+0x18e8b3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x18e8d8..+0x18e8db | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x194238..+0x194247 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x195258..+0x19525b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x195290..+0x1952bb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x1952e8..+0x1952f7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x195310..+0x195313 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x19a988..+0x19a9b7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x19a9ec..+0x19a9fb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x29d040..+0x29d043 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x29de10..+0x29de13 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3108..+0x2a310b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3148..+0x2a3187 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3188..+0x2a319b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a31b4..+0x2a31bf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a322c..+0x2a322f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3234..+0x2a3247 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3ab4..+0x2a3af3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3af4..+0x2a3b0f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a3cc0..+0x2a3cc3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a4874..+0x2a487b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a48e0..+0x2a48ff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5ad8..+0x2a5b17 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5b18..+0x2a5b2f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5dac..+0x2a5deb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5dec..+0x2a5dfb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5edc..+0x2a5f1b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5f1c..+0x2a5f5b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5f5c..+0x2a5f8b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a5fd8..+0x2a5fdb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a6000..+0x2a6003 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a6014..+0x2a6017 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a6030..+0x2a606b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a6140..+0x2a617f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2a6180..+0x2a619f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2b75fc..+0x2b75ff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2b76a4..+0x2b76a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2b7c08..+0x2b7c0b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2cda20..+0x2cda23 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2cda74..+0x2cda77 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2cdacc..+0x2cdb0b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2cdb0c..+0x2cdb0f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2cdb28..+0x2cdb2f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2e56a8..+0x2e56ab | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2f2d74..+0x2f2db3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2f2db4..+0x2f2ddf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2f2e4c..+0x2f2e5b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2fb01c..+0x2fb01f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2fb034..+0x2fb03f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x2fb050..+0x2fb053 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x3c2d64..+0x3c2d67 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x3c2db0..+0x3c2db3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x3c2e00..+0x3c2e03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x46fed0..+0x46ff0f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x46ff10..+0x46ff17 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x471908..+0x471947 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x471948..+0x471987 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x476418..+0x476457 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x476458..+0x476497 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x476498..+0x4764b7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x47655c..+0x476563 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x4d0720..+0x4d075f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x4d0760..+0x4d077f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x4d07cc..+0x4d0807 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x4d0818..+0x4d0857 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x4d0858..+0x4d087f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x4d0888..+0x4d08a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x524ab4..+0x524adb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x524adc..+0x524b03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5505a4..+0x5505a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5505e8..+0x5505eb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5505f4..+0x5505f7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x55e77c..+0x55e77f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560a44..+0x560a5f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560ab8..+0x560af7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560af8..+0x560b0b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560b28..+0x560b2b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560d48..+0x560d87 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560d88..+0x560dc3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x560e78..+0x560e7b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580244..+0x580247 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x58028c..+0x580293 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5803b8..+0x5803bb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580400..+0x58041b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580638..+0x58063b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5806c8..+0x5806cf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5807a0..+0x5807a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x5807d4..+0x5807db | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580a4c..+0x580a4f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580a60..+0x580a63 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580cfc..+0x580cff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580dd8..+0x580ddb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580e54..+0x580e57 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580e5c..+0x580e5f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580e6c..+0x580e73 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580e9c..+0x580edb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580edc..+0x580edf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x580f10..+0x580f37 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x587b48..+0x587b4b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x587b64..+0x587b6b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x62a5c4..+0x62a5cb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x62aef0..+0x62aef3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x62af0c..+0x62af13 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x62af3c..+0x62af3f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x62af88..+0x62afc7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x62afc8..+0x62afdf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x63082c..+0x630833 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x63083c..+0x630847 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6308a8..+0x6308ab | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6308f4..+0x6308f7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630a00..+0x630a3f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630a48..+0x630a57 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630aa8..+0x630ac7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630b04..+0x630b43 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630b44..+0x630b53 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630b6c..+0x630b9f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630bd8..+0x630bdb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630bf4..+0x630bf7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x630c34..+0x630c37 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631e6c..+0x631e6f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631e88..+0x631e9f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631ec4..+0x631ec7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631efc..+0x631f03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631f28..+0x631f4b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631fa4..+0x631fe3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x631fe4..+0x631ffb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x63204c..+0x632053 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632064..+0x63206b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632274..+0x63227b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632290..+0x63229b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632300..+0x632303 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632308..+0x632347 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632348..+0x632377 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6323a4..+0x6323a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6323b0..+0x6323ef | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6323f0..+0x6323f3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632458..+0x63245b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632484..+0x632487 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6324a8..+0x6324ab | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632524..+0x63252b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x632580..+0x6325af | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6325bc..+0x6325bf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f2dbc..+0x6f2dfb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f2dfc..+0x6f2e2f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f2ef8..+0x6f2efb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f2f08..+0x6f2f47 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f2f48..+0x6f2f87 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f2f88..+0x6f2fbf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f3e08..+0x6f3e0b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f5170..+0x6f5173 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6f9118..+0x6f911b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fa518..+0x6fa51b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fa804..+0x6fa807 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fba3c..+0x6fba3f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fcf20..+0x6fcf23 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fd040..+0x6fd043 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fd0f8..+0x6fd0fb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x6fd1b4..+0x6fd1b7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x7054f8..+0x7054fb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x70947c..+0x70947f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x70c724..+0x70c727 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x70c8cc..+0x70c8cf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x70d170..+0x70d173 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x70d438..+0x70d43b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x70d620..+0x70d623 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x7223ec..+0x7223ef | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72313c..+0x723147 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x723150..+0x723157 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bb18..+0x72bb1b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bb30..+0x72bb3f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bed4..+0x72bed7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72beec..+0x72bef3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bf08..+0x72bf0f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bf28..+0x72bf2f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bf34..+0x72bf37 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bf54..+0x72bf57 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72bf68..+0x72bf6b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72c938..+0x72c93b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72c9fc..+0x72c9ff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72f2c0..+0x72f2c3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72f8a4..+0x72f8a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72fa3c..+0x72fa3f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x72fbfc..+0x72fbff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0x736394..+0x736397 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdb79c..+0xdb79f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdb7a4..+0xdb7a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddb84..+0xddbc3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddbc4..+0xddc03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddc04..+0xddc43 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddc44..+0xddc83 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddc84..+0xddcc3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddcc4..+0xddd03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddd04..+0xddd43 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddd44..+0xddd47 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddd60..+0xddd9f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddda0..+0xddddf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddde0..+0xdde0f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddf98..+0xddfd7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xddfd8..+0xde017 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde018..+0xde057 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde058..+0xde06f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde508..+0xde50b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde520..+0xde55f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde560..+0xde59f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde5a0..+0xde5df | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde5e0..+0xde617 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xde86c..+0xde86f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdeac4..+0xdeac7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdec08..+0xdec0b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdec10..+0xdec4f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdec50..+0xdec8f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdec90..+0xdeccf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdecd0..+0xded03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf830..+0xdf833 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf840..+0xdf87f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf880..+0xdf8bf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf8c0..+0xdf8ff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf900..+0xdf93f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf940..+0xdf97f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf980..+0xdf9bf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdf9c0..+0xdf9ff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdfa00..+0xdfa1f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdfbf0..+0xdfc2f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdfc30..+0xdfc63 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdfe60..+0xdfe67 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdfe84..+0xdfec3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xdfec4..+0xdfef7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0010..+0xe0017 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0034..+0xe0073 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0074..+0xe00a7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0104..+0xe0143 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0144..+0xe0177 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe02b4..+0xe02f3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe02f4..+0xe0327 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0360..+0xe0363 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0384..+0xe03c3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe03c4..+0xe0403 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0404..+0xe0443 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0444..+0xe0483 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0484..+0xe04c3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe04c4..+0xe0503 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0504..+0xe0543 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0544..+0xe0583 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0584..+0xe05c3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe05c4..+0xe0603 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0604..+0xe0623 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe064c..+0xe068b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe068c..+0xe06cb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe06cc..+0xe070b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe070c..+0xe0747 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0750..+0xe078f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0790..+0xe0793 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe07b0..+0xe07e7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe07f8..+0xe0837 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0838..+0xe0877 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0878..+0xe08b3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe08bc..+0xe08bf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe08c8..+0xe0907 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0908..+0xe0947 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0948..+0xe0987 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0988..+0xe09b7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe09c4..+0xe0a03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0a04..+0xe0a43 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0a44..+0xe0a83 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0a84..+0xe0ac3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0acc..+0xe0b0b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0b0c..+0xe0b1f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0ba8..+0xe0bab | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0bc0..+0xe0bff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0c00..+0xe0c3f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0c40..+0xe0c7f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0c80..+0xe0cb3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0da0..+0xe0da3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0da0..+0xe0ddb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0dd4..+0xe0dd7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0ddc..+0xe0e1b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0e1c..+0xe0e4b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0e5c..+0xe0e5f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe0ed0..+0xe0ed3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe1b44..+0xe1b83 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe1b84..+0xe1b9b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe1c8c..+0xe1ccb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe1ccc..+0xe1ce3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe23f8..+0xe23ff | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe27b0..+0xe27b3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe27f0..+0xe27f3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe2870..+0xe2873 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe2ad8..+0xe2adf | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe2d1c..+0xe2d1f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe2d28..+0xe2d67 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe2d68..+0xe2d77 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe2f88..+0xe2fbb | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3040..+0xe3067 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3258..+0xe325f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3a84..+0xe3ac3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3ac4..+0xe3b03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3b04..+0xe3b43 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3b44..+0xe3b83 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3b84..+0xe3bc3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3bc4..+0xe3c03 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3c04..+0xe3c43 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3c44..+0xe3c6b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe3fc8..+0xe3fd7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe405c..+0xe405f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe4198..+0xe419b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe44e4..+0xe44e7 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe44f0..+0xe452f | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe4530..+0xe455b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe69dc..+0xe69df | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe6b2c..+0xe6b6b | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe6b6c..+0xe6bab | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe6bac..+0xe6bc3 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xe6d84..+0xe6d87 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | patch | +0xf194..+0xf197 | overlapping reserved bytes or exclusive handlers | 新增 / New |
| anjanath-lab 1.1.0 + gu-levels 0.9.21 | stock-table | item | Windows 两种顺序均初始化失败，秘传珠要求原版道具表，实得 3188 行。 | 原包见退出警告时不要保存。使用 tools/items 的共享登记补丁。 |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | stock-table | item | gu-levels requires the unextended item table | 新增 / New |

## 复核摘要 / Review by pair

完整位置与优先级见命令行 --json 或 --all。reserved 仅来自 Monster-Ports 预留，未计入自制或 RM-API 数量。

| 模块 | 规则 | 数量 | 前三个位置 |
|---|---|---:|---|
| 4002-Rise-Bow 4.0.1 + 4100-Rise-GS 4.6.0 | hook | 34 | +0x169548, +0x268818, +0x26934 |
| 4002-Rise-Bow 4.0.1 + 4200-HS-Blade 0.54.0 | hook | 13 | +0x268818, +0x27c6a0, +0x27c6d4 |
| 4002-Rise-Bow 4.0.1 + cb-combat 4.1 | hook | 21 | +0x169548, +0x28015c, +0x2a2720 |
| 4002-Rise-Bow 4.0.1 + dianshu-rm 3.1.0 | hook | 5 | +0x1696fc, +0x2ee508, +0x2f4ee0 |
| 4002-Rise-Bow 4.0.1 + frontier-five 1.2.0 | hook | 2 | +0x27c6a0, +0x27c6d4 |
| 4002-Rise-Bow 4.0.1 + gu-levels 0.9.21 | hook | 5 | +0x1696fc, +0x2ee508, +0x2f4ee0 |
| 4002-Rise-Bow 4.0.1 + rise-db 2.2.0 | hook | 13 | +0x169548, +0x2878a0, +0x2a2720 |
| 4002-Rise-Bow 4.0.1 + rise-hammer 0.8.9 | hook | 11 | +0x2878a0, +0x2a2720, +0x2e846c |
| 4002-Rise-Bow 4.0.1 + rise-ls 3.8 | hook | 21 | +0x169548, +0x268818, +0x28015c |
| 4002-Rise-Bow 4.0.1 + rise-mobile-medicine 2.2 | hook | 4 | +0x2a5ce4, +0x2e9720, +0x955c84 |
| 4002-Rise-Bow 4.0.1 + rise-sa 2.7.0 | hook | 17 | +0x169548, +0x2878a0, +0x2a2720 |
| 4100-Rise-GS 4.6.0 + 4200-HS-Blade 0.54.0 | hook | 17 | +0x170968, +0x175ff4, +0x178b00 |
| 4100-Rise-GS 4.6.0 + cb-combat 4.1 | hook | 24 | +0x169548, +0x175ff4, +0x178b00 |
| 4100-Rise-GS 4.6.0 + dianshu-rm 3.1.0 | hook | 4 | +0x170968, +0x178b00, +0x2f4ee0 |
| 4100-Rise-GS 4.6.0 + frontier-five 1.2.0 | hook | 3 | +0x27c6a0, +0x27c6d4, +0x3078b8 |
| 4100-Rise-GS 4.6.0 + gu-levels 0.9.21 | hook | 4 | +0x170968, +0x178b00, +0x2f4ee0 |
| 4100-Rise-GS 4.6.0 + rise-db 2.2.0 | hook | 13 | +0x169548, +0x2878a0, +0x2a2720 |
| 4100-Rise-GS 4.6.0 + rise-hammer 0.8.9 | hook | 12 | +0x2878a0, +0x2a2720, +0x2e846c |
| 4100-Rise-GS 4.6.0 + rise-ls 3.8 | hook | 24 | +0x169548, +0x170968, +0x268818 |
| 4100-Rise-GS 4.6.0 + rise-mobile-medicine 2.2 | hook | 5 | +0x2a5ce4, +0x2e9720, +0x2f0c9c |
| 4100-Rise-GS 4.6.0 + rise-sa 2.7.0 | hook | 19 | +0x169548, +0x175ff4, +0x178b00 |
| 4200-HS-Blade 0.54.0 + cb-combat 4.1 | hook | 15 | +0x175ff4, +0x178b00, +0x21a90 |
| 4200-HS-Blade 0.54.0 + dianshu-rm 3.1.0 | hook | 7 | +0x170968, +0x178b00, +0x2ee508 |
| 4200-HS-Blade 0.54.0 + frontier-five 1.2.0 | hook | 4 | +0x27c6a0, +0x27c6d4, +0x2f0670 |
| 4200-HS-Blade 0.54.0 + gu-levels 0.9.21 | hook | 7 | +0x170968, +0x178b00, +0x2ee508 |
| 4200-HS-Blade 0.54.0 + rise-db 2.2.0 | hook | 5 | +0x21a90, +0x2ee508, +0x2f4ee0 |
| 4200-HS-Blade 0.54.0 + rise-hammer 0.8.9 | hook | 4 | +0x2ee508, +0x2f4ee0, +0x3078b8 |
| 4200-HS-Blade 0.54.0 + rise-ls 3.8 | hook | 10 | +0x170968, +0x268818, +0x2ab670 |
| 4200-HS-Blade 0.54.0 + rise-sa 2.7.0 | hook | 8 | +0x175ff4, +0x178b00, +0x2ee508 |
| azure-rathalos 0.4.0 + cb-combat 4.1 | hook | 1 | +0x48c4f0 |
| azure-rathalos 0.4.0 + pink-rathian 0.4.0 | scoped | 2 | +0x684b4, +0xd0ca90 |
| azure-rathalos 0.4.0 + stygian-zinogre 0.8.0 | scoped | 1 | +0x684b4 |
| better-camera 2.0.0-preview.1 + yukumo-hall 0.9.6 | hook | 2 | +0x1c33c, +0x1c358 |
| bow-spread 1.0.0 + free-transmog 2.0 | hook | 2 | +0x887810, +0x88784c |
| bow-spread 1.0.0 + guild-medal 1.2.1 | hook | 2 | +0x887810, +0x88784c |
| bow-spread 1.0.0 + monster-hide 0.3 | hook | 2 | +0x887810, +0x88784c |
| bow-spread 1.0.0 + no-area-move 0.1.0 | hook | 2 | +0x887810, +0x88784c |
| bow-spread 1.0.0 + quest-slowmo 0.1.6 | hook | 2 | +0x887810, +0x88784c |
| bow-spread 1.0.0 + three-palicos 0.4.2 | hook | 2 | +0x887810, +0x88784c |
| cb-combat 4.1 + dianshu-rm 3.1.0 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| cb-combat 4.1 + dianshu-rm 3.1.0 | hook | 7 | +0x178b00, +0x2ad288, +0x2ee508 |
| cb-combat 4.1 + frontier-five 1.2.0 | hook | 2 | +0x2f0670, +0x3078b8 |
| cb-combat 4.1 + gu-levels 0.9.21 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| cb-combat 4.1 + gu-levels 0.9.21 | hook | 7 | +0x178b00, +0x2ad288, +0x2ee508 |
| cb-combat 4.1 + rise-db 2.2.0 | hook | 18 | +0x169548, +0x17cf40, +0x21a90 |
| cb-combat 4.1 + rise-hammer 0.8.9 | arc | 7 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| cb-combat 4.1 + rise-hammer 0.8.9 | hook | 15 | +0x2a2720, +0x2e846c, +0x2ee508 |
| cb-combat 4.1 + rise-ls 3.8 | arc | 7 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| cb-combat 4.1 + rise-ls 3.8 | hook | 34 | +0x141b70, +0x146560, +0x146cb8 |
| cb-combat 4.1 + rise-mobile-medicine 2.2 | hook | 5 | +0x2a5ce4, +0x2e9720, +0x2f0c9c |
| cb-combat 4.1 + rise-sa 2.7.0 | arc | 7 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| cb-combat 4.1 + rise-sa 2.7.0 | hook | 24 | +0x169548, +0x175ff4, +0x178b00 |
| dianshu-rm 3.1.0 + free-transmog 2.0 | hook | 1 | +0x713db8 |
| dianshu-rm 3.1.0 + frontier-five 1.2.0 | hook | 2 | +0x2f0670, +0x97ddc |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | arc | 17 | arc/facility/blacksmith.arc, chs/arc/resident_chs.arc, chs/arc/result_chs.arc |
| dianshu-rm 3.1.0 + gu-levels 0.9.21 | hook | 81 | +0x1182604, +0x11828d0, +0x1187aec |
| dianshu-rm 3.1.0 + rise-db 2.2.0 | hook | 3 | +0x16b15c, +0x2ee508, +0x2f4ee0 |
| dianshu-rm 3.1.0 + rise-hammer 0.8.9 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| dianshu-rm 3.1.0 + rise-hammer 0.8.9 | hook | 3 | +0x16b15c, +0x2ee508, +0x2f4ee0 |
| dianshu-rm 3.1.0 + rise-ls 3.8 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| dianshu-rm 3.1.0 + rise-ls 3.8 | hook | 4 | +0x16c0c0, +0x170968, +0x2ee508 |
| dianshu-rm 3.1.0 + rise-mobile-medicine 2.2 | hook | 1 | +0x2fafc4 |
| dianshu-rm 3.1.0 + rise-sa 2.7.0 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| dianshu-rm 3.1.0 + rise-sa 2.7.0 | hook | 3 | +0x178b00, +0x2ee508, +0x2f4ee0 |
| free-transmog 2.0 + gu-levels 0.9.21 | hook | 1 | +0x713db8 |
| free-transmog 2.0 + guild-medal 1.2.1 | hook | 2 | +0x887810, +0x88784c |
| free-transmog 2.0 + monster-hide 0.3 | hook | 2 | +0x887810, +0x88784c |
| free-transmog 2.0 + no-area-move 0.1.0 | hook | 2 | +0x887810, +0x88784c |
| free-transmog 2.0 + quest-slowmo 0.1.6 | hook | 2 | +0x887810, +0x88784c |
| free-transmog 2.0 + three-palicos 0.4.2 | hook | 2 | +0x887810, +0x88784c |
| frontier-five 1.2.0 + gu-levels 0.9.21 | hook | 2 | +0x2f0670, +0x97ddc |
| frontier-five 1.2.0 + rise-db 2.2.0 | hook | 1 | +0x3078b8 |
| frontier-five 1.2.0 + rise-hammer 0.8.9 | hook | 1 | +0x3078b8 |
| frontier-five 1.2.0 + rise-ls 3.8 | hook | 1 | +0x3078b8 |
| frontier-five 1.2.0 + rise-sa 2.7.0 | hook | 1 | +0x3078b8 |
| frontier-five 1.2.0 + yukumo-hall 0.9.6 | hook | 1 | +0x3da8fc |
| gu-levels 0.9.21 + mhfz-em140 reserved | stock-table | 1 | item |
| gu-levels 0.9.21 + rise-db 2.2.0 | hook | 3 | +0x16b15c, +0x2ee508, +0x2f4ee0 |
| gu-levels 0.9.21 + rise-hammer 0.8.9 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| gu-levels 0.9.21 + rise-hammer 0.8.9 | hook | 3 | +0x16b15c, +0x2ee508, +0x2f4ee0 |
| gu-levels 0.9.21 + rise-ls 3.8 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| gu-levels 0.9.21 + rise-ls 3.8 | hook | 4 | +0x16c0c0, +0x170968, +0x2ee508 |
| gu-levels 0.9.21 + rise-mobile-medicine 2.2 | hook | 1 | +0x2fafc4 |
| gu-levels 0.9.21 + rise-sa 2.7.0 | arc | 3 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| gu-levels 0.9.21 + rise-sa 2.7.0 | hook | 3 | +0x178b00, +0x2ee508, +0x2f4ee0 |
| guild-medal 1.2.1 + monster-hide 0.3 | hook | 2 | +0x887810, +0x88784c |
| guild-medal 1.2.1 + no-area-move 0.1.0 | hook | 2 | +0x887810, +0x88784c |
| guild-medal 1.2.1 + quest-slowmo 0.1.6 | hook | 2 | +0x887810, +0x88784c |
| guild-medal 1.2.1 + three-palicos 0.4.2 | hook | 2 | +0x887810, +0x88784c |
| monster-hide 0.3 + no-area-move 0.1.0 | hook | 2 | +0x887810, +0x88784c |
| monster-hide 0.3 + quest-slowmo 0.1.6 | hook | 2 | +0x887810, +0x88784c |
| monster-hide 0.3 + three-palicos 0.4.2 | hook | 2 | +0x887810, +0x88784c |
| no-area-move 0.1.0 + quest-slowmo 0.1.6 | hook | 2 | +0x887810, +0x88784c |
| no-area-move 0.1.0 + three-palicos 0.4.2 | hook | 2 | +0x887810, +0x88784c |
| pink-rathian 0.4.0 + stygian-zinogre 0.8.0 | scoped | 1 | +0x684b4 |
| qtan 1.0.14 + yukumo-hall 0.9.6 | hook | 1 | +0x894ff0 |
| quest-slowmo 0.1.6 + three-palicos 0.4.2 | hook | 2 | +0x887810, +0x88784c |
| rise-db 2.2.0 + rise-hammer 0.8.9 | hook | 15 | +0x16b15c, +0x2878a0, +0x2a2720 |
| rise-db 2.2.0 + rise-ls 3.8 | hook | 16 | +0x169548, +0x2878a0, +0x2a2720 |
| rise-db 2.2.0 + rise-mobile-medicine 2.2 | hook | 2 | +0x955c84, +0x956aa0 |
| rise-db 2.2.0 + rise-sa 2.7.0 | hook | 16 | +0x169548, +0x17cf40, +0x2878a0 |
| rise-hammer 0.8.9 + rise-ls 3.8 | arc | 7 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| rise-hammer 0.8.9 + rise-ls 3.8 | hook | 15 | +0x2878a0, +0x2a2720, +0x2e846c |
| rise-hammer 0.8.9 + rise-mobile-medicine 2.2 | hook | 1 | +0x2f0c9c |
| rise-hammer 0.8.9 + rise-sa 2.7.0 | arc | 7 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| rise-hammer 0.8.9 + rise-sa 2.7.0 | hook | 15 | +0x2878a0, +0x2a2720, +0x2e846c |
| rise-ls 3.8 + rise-mobile-medicine 2.2 | hook | 5 | +0x2a5ce4, +0x2e9720, +0x2f0c9c |
| rise-ls 3.8 + rise-sa 2.7.0 | arc | 7 | chs/arc/village/common_chs.arc, cht/arc/village/common_cht.arc, eng/arc/village/common_eng.arc |
| rise-ls 3.8 + rise-sa 2.7.0 | hook | 21 | +0x169548, +0x17260c, +0x24e54 |
| rise-ls 3.8 + rise-sharpness 1.1.2 | arc | 7 | chs/arc/quest_chs.arc, cht/arc/quest_cht.arc, eng/arc/quest_eng.arc |
| rise-mobile-medicine 2.2 + rise-sa 2.7.0 | hook | 3 | +0x2f0c9c, +0x955c84, +0x956aa0 |
| rise-sa 2.7.0 + rise-sharpness 1.1.2 | hook | 1 | +0xa4fc9c |

## 登记表 / Inventory

入口数含登记库链接的预留。0 只表示没有记录。各模块的 evidence 字段说明取证范围。

| 来源 | 模块 | 名称 | 版本 | 后端 | Hook / 补丁 | 资源 |
|---|---|---|---|---|---:|---:|
| rm-api | [4002-Rise-Bow](mods/4002-Rise-Bow/mod.json) | 崛起弓箭 | 4.0.1 | native | 69 | 37 |
| rm-api | [4100-Rise-GS](mods/4100-Rise-GS/mod.json) | 崛起大剑 | 4.6.0 | wasm | 55 | 52 |
| rm-api | [4200-HS-Blade](mods/4200-HS-Blade/mod.json) | 黑伤·炽刃 | 0.54.0 | wasm | 40 | 6 |
| rm-api | [better-camera](mods/better-camera/mod.json) | 更好的镜头 | 2.0.0-preview.1 | native | 3 | 0 |
| rm-api | [dianshu-rm](mods/dianshu-rm/mod.json) | 秘传珠兼容版 12 · 精简 v3 · RM | 3.1.0 | wasm | 423 | 22 |
| rm-api | [frontier-five](mods/frontier-five/mod.json) | 极之型五武器 | 1.2.0 | wasm | 8 | 7 |
| rm-api | [gu-levels](mods/gu-levels/mod.json) | 秘传珠 12 点数制（允许免素材） | 0.9.21 | wasm | 423 | 23 |
| rm-api | [hunter-wardrobe](mods/hunter-wardrobe/mod.json) | 猎人衣橱 | 3.1.0 | native | 0 | 0 |
| rm-api | [qtan](mods/qtan/mod.json) | Q 弹 | 1.0.14 | lua | 2 | 0 |
| rm-api | [yukumo-hall](mods/yukumo-hall/mod.json) | 结云村集会浴场 | 0.9.6 | native | 14 | 0 |
| team | [anjanath-lab](mods/anjanath-lab/mod.json) | 冰原蛮颚龙 | 1.1.0 | native | 0 | 12 |
| team | [asong-hp](mods/asong-hp/mod.json) | 怪物血条 | 1.0.0 | native | 0 | 0 |
| team | [azure-rathalos](mods/azure-rathalos/mod.json) | 4G 苍火龙 | 0.4.0 | native | 4 | 12 |
| team | [bow-spread](mods/bow-spread/mod.json) | MHGU 弓散射角度 | 1.0.0 | native | 3 | 1 |
| team | [cb-combat](mods/cb-combat/mod.json) | 凌光盾斧 | 4.1 | native | 79 | 23 |
| team | [free-transmog](mods/free-transmog/mod.json) | 自由幻化 | 2.0 | native | 36 | 84 |
| team | [guild-medal](mods/guild-medal/mod.json) | 公会奖章 · 救世的猎人 | 1.2.1 | native | 3 | 1 |
| team | [hunt-collections](mods/hunt-collections/mod.json) | 怪猎任务合集 | 1.3.0 | native | 7 | 0 |
| team | [molten-tigrex](mods/molten-tigrex/mod.json) | 4G 大轰龙 | 0.4.0 | native | 0 | 12 |
| team | [monster-corpses](mods/monster-corpses/mod.json) | 怪物尸体保留 | 0.4.0 | native | 2 | 0 |
| team | [monster-hide](mods/monster-hide/mod.json) | 怪物显隐 | 0.3 | native | 2 | 1 |
| team | [monster-teleport](mods/monster-teleport/mod.json) | 大怪区域传送 | 0.3 | native | 0 | 1 |
| team | [native-menu](mods/native-menu/mod.json) | 原版菜单 MOD 开关 | 0.5.4 | native | 3 | 0 |
| team | [no-area-move](mods/no-area-move/mod.json) | 无边缘传送 | 0.1.0 | native | 3 | 0 |
| team | [palico-no-aggro](mods/palico-no-aggro/mod.json) | 随从猫无仇恨 | 0.2 | native | 4 | 0 |
| team | [pink-rathian](mods/pink-rathian/mod.json) | 4G 樱火龙 | 0.4.0 | native | 3 | 12 |
| team | [progressive-sharpen](mods/progressive-sharpen/mod.json) | 逐次磨刀与翻滚取消 | 0.4 | native | 3 | 0 |
| team | [quest-batch-clear](mods/quest-batch-clear/mod.json) | 任务柜台批量完成 | 1.1.0 | native | 2 | 0 |
| team | [quest-slowmo](mods/quest-slowmo/mod.json) | 任务完成慢镜头 | 0.1.6 | native | 8 | 1 |
| team | [rise-db](mods/rise-db/mod.json) | 曙光双刀 | 2.2.0 | native | 35 | 3 |
| team | [rise-hammer](mods/rise-hammer/mod.json) | 曙光大锤 | 0.8.9 | native | 25 | 10 |
| team | [rise-ls](mods/rise-ls/mod.json) | 崛起风格太刀 | 3.8 | native | 73 | 27 |
| team | [rise-mobile-medicine](mods/rise-mobile-medicine/mod.json) | 崛起移动用药 | 2.2 | native | 16 | 0 |
| team | [rise-sa](mods/rise-sa/mod.json) | 崛起风格斩斧 | 2.7.0 | native | 39 | 19 |
| team | [rise-sharpness](mods/rise-sharpness/mod.json) | 崛起原生斩味条 | 1.1.2 | native | 1 | 9 |
| team | [stygian-zinogre](mods/stygian-zinogre/mod.json) | 狱狼龙 | 0.8.0 | native | 15 | 12 |
| team | [sunbreak-lunagaron](mods/sunbreak-lunagaron/mod.json) | 曙光冰狼龙 | 0.7.0 | native | 0 | 12 |
| team | [three-palicos](mods/three-palicos/mod.json) | 三只随从猫 | 0.4.2 | native | 15 | 2 |

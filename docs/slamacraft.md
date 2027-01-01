# slamacraft · 武器模组 / Weapon mods

[公开快照 40d37f3](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/README.md) · [构建条件](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/BUILDING.md) · [正式版登记](../REPORT.md) · [弓箭开发预留](../reservations/4002-Rise-Bow.json)

三个入口共用一个上游提交。点击模块 ID 查看源码登记，点击开发版本查看运行时入口。这里只关联公开源码，不导入代码或游戏素材。自研部分适用上游的 [PolyForm Noncommercial 1.0.0](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/LICENSE)，另见[第三方声明](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/THIRD_PARTY_NOTICES.md)。公开快照不含全部构建输入。

| 运行 ID / Runtime ID | 正式登记 / Registry | 开发源码 / Source | 核对范围 / Scope |
| --- | --- | --- | --- |
| [4002-Rise-Bow](../sources/4002-Rise-Bow/source.json) | [4.0.1](../mods/4002-Rise-Bow/mod.json) | [崛起弓箭 4.0.26](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/native/relink/runtime.c) | W10 · Native ABI 17。下表列出相对 4.0.1 的部分增量。 |
| [4100-Rise-GS](../sources/4100-Rise-GS/source.json) | [4.18.0](../mods/4100-Rise-GS/mod.json) | [崛起大剑 4.21.0](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/great-sword/native/relink/wasm.c) | W00 · WASM。[49 个站点](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/great-sword/native/relink/portable/sites.def)、3 个初始入口、4 个条件入口和 3 处补丁与[旧表](../mods/4100-Rise-GS/hooks.csv)的位置一致。 |
| [4200-HS-Blade](../sources/4200-HS-Blade/source.json) | [0.54.0](../mods/4200-HS-Blade/mod.json) | [黑伤·炽刃 AQ054 / AQ053](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/long-sword/native/relink/wasm.c) | W07 · WASM。[默认联机版 AQ054](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/long-sword/tools/build_relink.py) 的 35 个候选回调和 5 个槽位与[旧表](../mods/4200-HS-Blade/hooks.csv)的地址对应。离线 AQ053 不含 6 个联机回调，不能沿用全部采样。[太刀混装记录](fixes.md)仅覆盖原测试版本。 |

## 弓箭 4.0.26 · 开发预留 / Development delta

以下 11 处在 [4.0.1 登记](../mods/4002-Rise-Bow/hooks.csv)之外。按 GU 1.4.0 主程序相对地址记录，可能需要特定动作、配置或其他模组才会启用。共享入口表示需要复核，不等于已复现冲突。

| 位置 / Offset | 源码与条件 / Source and condition | 需要复核 / Review |
| --- | --- | --- |
| `+0xe79e8` | [任务狩技提示](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/native/relink/quest_art.inc) AFTER 10，可改返回值。 | 本机弓满足条件时只跳过两处任务提示，其他狩技数量查询保持原值。 |
| `+0x66f0a8`、`+0x678894`、`+0x793424` | [快捷键](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/native/relink/shortcuts.inc) AROUND 10。 | 与大剑共用，首处还与 native-menu 共用。正反顺序检查菜单、聊天、触屏与 ZR 恢复。 |
| `+0x170968`、`+0x47a6c0` | [命中观察与重复更新](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/plugins/rise-bow/src/dragon_projectile.rs) AROUND 10，可延迟安装。 | 第一处与大剑、炽刃、rise-ls 和 gu-levels 共用。触发后检查命中是否遗漏或重复。 |
| `+0x9d6f8`、`+0x178660` | [命中队列](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/plugins/rise-bow/src/switch_hit.rs)和[绑定攻击](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/plugins/rise-bow/src/switch_bind.rs) AROUND 10。 | 两处都与 gu-levels 共用，分别检查命中和部位计算。 |
| `+0x27140`、`+0x272ec`、`+0x1730d64` | [镜头兼容分支](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/plugins/rise-bow/src/aim_shoulder.rs)：共享镜头路径在两处调用前 4 字节起各占 8 字节；特定碰撞入口走 4 字节虚表槽。 | 条件性独占，三处不一定同时生效。检查不同加载顺序下的瞄准及镜头还原。 |

[默认构建](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/plugins/rise-bow/relink/Cargo.toml)启用 `peer-playback`。[蓄力追击](https://github.com/slamacraft/mhgu_mod_project/blob/40d37f39bc67f77ea3b0ada36a42843e421b4187/weapons/bow/plugins/rise-bow/src/charge_followup.rs)的三个调用点已在旧表中。若改为禁用该特性，另查可选的 `+0x48c4f0` 与 cb-combat 的共享情况。不要把只做指令校验的地址当作新增写入。

后续更新先用 `python tools/team.py list 4002-Rise-Bow` 查看正式登记和开发增量，再用 `python tools/team.py check` 查重。正式登记升级时，按实际安装包和运行采样核对资源、条件入口和加载顺序，移除已纳入正式版的预留。

These are pinned, partial public sources, not release packages. The bow reservation covers additional conditional sites found in the default source configuration. It does not replace the release inventory. Matching addresses do not certify the build, resource contents, multiplayer behavior or load-order compatibility.

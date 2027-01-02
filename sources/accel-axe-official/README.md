# 爆速斧 / Accel Axe — Runtime Mods 源码

作者 / Author: **艾欧迪奥 / MHRelink项目组**（GitHub: `loki427`）

本目录是 `accel-axe-official` **0.13.9 定向回退重建 r2** 的公开源码，供 MHGUXX-Relink
团队审核、复现和共同维护。兼容登记见
[`../../mods/accel-axe-official/mod.json`](../../mods/accel-axe-official/mod.json)
及同目录的 `hooks.csv`。本目录只包含允许公开和共同维护的源码、文本、构建说明与许可
声明；游戏资源、二进制、存档、密钥、私人路径、原始日志、截图和安装包不在本仓库。

Source for the 0.13.9 rollback rebuild (r2) of the Accel Axe Runtime Mod.
The runtime version string remains 0.13.9. This rebuild keeps only the hidden
MHXR weapon data and the added drawn-Dash steering flags on the 0.13.9 base.
The compatibility registration is under `mods/accel-axe-official/`. Game
assets, binaries, captures and release packages are intentionally excluded.

## 内容 / Contents

- `runtime/` — 运行时代码与数据，对应发布包内的
  `runtime_mods/accel-axe-official/`。入口是 `runtime/main.lua`，清单是
  `runtime/mod.ini`。
  - `runtime/manual.md` 与运行时 `manual.txt` 逐字节相同。仓库的源码导入器
    不接受该通用 `.txt` 文件名；组装时改回 `manual.txt`。详见
    [BUILD.md](BUILD.md)。
- `tools/` — 发布树验证与手册导出脚本，需要在按 BUILD.md 组装好的发布树上运行。
- `guides/` — 从手册数据导出的独立 Markdown/CSV 操作指南。
- [BUILD.md](BUILD.md) — 目录映射、外部资源清单、0.13.9 r2 发布树组装与验证步骤。
- `LICENSE` — 本项目原创代码、内容数据和文档的 MIT 许可。
- `NOTICE`、`THIRD_PARTY_NOTICES.txt` — 上游 MIT 作者署名和 CAPCOM 游戏素材声明。

## 版本与环境 / Version and environment

- 本回退重建以正式 0.13.9 为基线，只保留两项后续改动：78 件隐藏的
  MHXR 先行登记装备（ID `5002..5079`，不进入商店、工房或强化配方），以及
  为持刀喷射冲刺/蓄力冲刺（70/71/73/81/109）和拔刀喷射（80/104）添加的
  `steer` 数据及对应手册说明。运行时、清单和动作挂点保持 0.13.9 基线。
- 0.13.9 r2 是纯 Lua 的官方 Runtime Mods 模组，目标环境为 official
  MHGUXX-Relink 1.0-preview、MHGU 1.4.0、Runtime Mods API v1。没有本机
  DLL、编译产物或宿主补丁。
- 主要实现：独立风格/武器类型 18、85 件装备定义（7 件原有 + 78 件隐藏
  先行登记）、79 个动作、Fuel / Accel /
  Full Accel 状态、官方 `content.json` 生产与强化配方、运行时金手指交易适配、
  六页猎人笔记操作手册，以及可由玩家拖动并持久化位置的独立前景能量槽 HUD。
- 0.13.9 的能量槽用 `rm.register_controller_v1` 的 HUD 回调和 `rm.hud_image`
  绘制在官方前景 UI 上，不创建或移动 GU 原生 HUD 分组/精灵。验证记录和兼容
  摘要见已合入的 `mods/accel-axe-official/` 登记及发布包。
- 本回退构建不含后续版本的助战猎人协作/独立能量，也不含 0.14.1/0.14.2 的
  收刀挂点修复；这些行为恢复为 0.13.9 基线。

## 许可与署名 / License and credits

- 本项目原创的 Lua、内容数据、手册文本、工具与文档采用 MIT 许可；见
  [`LICENSE`](LICENSE)。
- 动作/命中数据、音效事件表、PEL 路由表和 HUD 帧表的上游 MIT 来源与版权声明
  见 [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt)。
- 模型、贴图、动作库、音效和加工图标等游戏资源属于 CAPCOM 素材，不在本仓库
  中；其使用与分发受玩家自身权利约束。
- 作者授权在本仓库公开源码并允许 MHRelink 团队共同维护；记录在生成的
  `source.json` 的 `authors` 和 `permission` 字段中。

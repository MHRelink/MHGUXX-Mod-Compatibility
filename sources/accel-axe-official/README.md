# 爆速斧 / Accel Axe — Runtime Mods 源码

作者 / Author: **艾欧迪奥 / MHRelink项目组**（GitHub: `loki427`）

本目录是 `accel-axe-official` **0.14.2** 的公开源码，供 MHGUXX-Relink
团队审核、复现和共同维护。兼容登记见
[`../../mods/accel-axe-official/mod.json`](../../mods/accel-axe-official/mod.json)
及同目录的 `hooks.csv`。本目录只包含允许公开和共同维护的源码、文本、构建说明与许可
声明；游戏资源、二进制、存档、密钥、私人路径、原始日志、截图和安装包不在本仓库。

Source for the released 0.14.2 Accel Axe Runtime Mod. The compatibility
registration is under `mods/accel-axe-official/`. Game assets, binaries,
captures and release packages are intentionally excluded from this repository.

## 内容 / Contents

- `runtime/` — 运行时代码与数据，对应发布包内的
  `runtime_mods/accel-axe-official/`。入口是 `runtime/main.lua`，清单是
  `runtime/mod.ini`。
  - `runtime/manual.md` 与运行时 `manual.txt` 逐字节相同。仓库的源码导入器
    不接受该通用 `.txt` 文件名；组装时改回 `manual.txt`。详见
    [BUILD.md](BUILD.md)。
- `tools/` — 发布树验证与手册导出脚本，需要在按 BUILD.md 组装好的发布树上运行。
- `guides/` — 从手册数据导出的独立 Markdown/CSV 操作指南。
- [BUILD.md](BUILD.md) — 目录映射、外部资源清单、0.14.2 发布树组装与验证步骤。
- `LICENSE` — 本项目原创代码、内容数据和文档的 MIT 许可。
- `NOTICE`、`THIRD_PARTY_NOTICES.txt` — 上游 MIT 作者署名和 CAPCOM 游戏素材声明。

## 版本与环境 / Version and environment

- 0.14.2 是纯 Lua 的官方 Runtime Mods 模组，目标环境为 official
  MHGUXX-Relink 1.0-preview、MHGU 1.4.0、Runtime Mods API v1。没有本机
  DLL、编译产物或宿主补丁。
- 主要实现：独立风格/武器类型 18、85 件装备定义（7 件旧版，其中 4613
  骨质爆速斧保留原定义；78 件 MHXR v0282 先行登记）、79 个动作、Fuel / Accel /
  Full Accel 状态、官方 `content.json` 生产与强化配方、运行时金手指交易适配、
  六页猎人笔记操作手册，以及可由玩家拖动并持久化位置的独立前景能量槽 HUD。
- 0.14.0 的能量槽用 `rm.register_controller_v1` 的 HUD 回调和 `rm.hud_image`
  绘制在官方前景 UI 上，不创建或移动 GU 原生 HUD 分组/精灵。验证记录和兼容
  摘要见已合入的 `mods/accel-axe-official/` 登记及发布包。
- 0.14.0 增加按 actor 隔离的助战猎人能量/动作控制、78 件待开放 MHXR 装备
  数据，以及持刀喷射冲刺转向。助战集成通过官方 `rm.shared_get` /
  `rm.shared_set` / `rm.mod_loaded` 可选调用协作，需要 `counter-support-rm`
  1.5.0 与带可选按角色内容控制器、装备目录导出的宿主兼容构建；未安装或不
  支持时，玩家自己的武器循环保持独立可用。
- 0.14.1 修复旧村庄收刀时只读残留 bit0 而误挂左手的问题；0.14.2 进一步把
  `0001:03e8` 城镇收刀待机直接判定为已收刀，避免较慢启动阶段武器显示字节
  尚未稳定时出现短暂手持。两处修复共用 `actor_pose_drawn`，不会改变正常
  拔刀、持刀待机和攻击动作的挂点逻辑。

## 许可与署名 / License and credits

- 本项目原创的 Lua、内容数据、手册文本、工具与文档采用 MIT 许可；见
  [`LICENSE`](LICENSE)。
- 动作/命中数据、音效事件表、PEL 路由表和 HUD 帧表的上游 MIT 来源与版权声明
  见 [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt)。
- 模型、贴图、动作库、音效和加工图标等游戏资源属于 CAPCOM 素材，不在本仓库
  中；其使用与分发受玩家自身权利约束。
- 作者授权在本仓库公开源码并允许 MHRelink 团队共同维护；记录在生成的
  `source.json` 的 `authors` 和 `permission` 字段中。

# 构建与验证 / Build and verification

## 环境 / Requirements

- Official MHGUXX-Relink **1.0-preview**，Runtime Mods API v1，MHGU **1.4.0**。
- 纯 Lua 运行时，**无需编译器、SDK 或本机二进制**。Windows 与 Android/OHOS
  使用同一套 Lua 源码；0.14.2 的实机验证在 Windows 1.0-preview 的兼容宿主上完成。
- 仅验证/导出工具需要 Python 3.10 或更高版本；运行时不需要 Python。

## 源码到运行时的映射 / Source-to-runtime mapping

- `runtime/*.lua`、`runtime/mod.ini`、`runtime/content.json` 复制到
  `runtime_mods/accel-axe-official/`。
- `runtime/manual.md` 复制为 `runtime_mods/accel-axe-official/manual.txt`。
  该文件是原运行时 `manual.txt` 的逐字节副本，只因为仓库源码导入器不接受
  该通用 `.txt` 文件名而改名；内容不要改动。
- `guides/爆速斧武器操作指南.md` 与 `.csv` 复制到发布包根目录，并各复制一份
  到 `runtime_mods/accel-axe-official/`（0.14.2 验证器检查两处副本）。
- `tools/verify_content.py` 与 `tools/export_manual.py` 放在发布包根目录的
  `tools/` 下。
- `runtime/` 的名称只是为了绕开本仓库对 `runtime_mods/` 目录的源码导入限制；
  它本身就是运行时模组目录的源码。
- 玩家发布说明、证据、截图和安装压缩包属于发布包，不在此仓库，也不是运行
  所需的构建产物。

## 外部游戏资源 / External runtime resources

以下文件属于游戏素材或由任务内图集复制而来，**不进入本仓库**。要组装和验证
0.14.2，请从作者发布的 0.14.2 包复制到对应的运行时目录：

| 运行时相对路径 | 大小（字节） | SHA-256 |
|---|---:|---|
| `assets/gauge_atlas.png` | 123040 | `b0ebc976ac5d06c95c026b546d0dfdefd59a560772850bad24ddda2cd8647de5` |
| `romfs/nativeNX/arc/xr/accel_axe_resources.arc` | 3783707 | `80660125ed906efe5eef84155fc04869a9a5226011a49f173bc94d4d4b8e4ccf` |
| `romfs/nativeNX/GUI/xr_accel_axe/icon.tex` | 16408 | `111994aa673b9c8c48144e46b794bfe2a5f6827c46229fdb64176081f3d4d0a9` |

`assets/gauge_atlas.png`（1280×1024 RGBA PNG）是同一个本地 HUD 图集为官方前景
自定义 HUD 准备的副本；ARC 与 icon 是从本地 MHXR 数据生成的游戏资源。它们都
受 CAPCOM 素材权利约束，详见 `NOTICE` 与 `THIRD_PARTY_NOTICES.txt`，不要在
没有相应权利时提交到 Git。

## 组装示例 / Assemble

在一个构建目录中建立如下结构：

```text
<build>/
  runtime_mods/
    accel-axe-official/
  tools/
    verify_content.py
    export_manual.py
  <guide>.md
  <guide>.csv
```

1. 把 `runtime/` 中所有文件复制到 `runtime_mods/accel-axe-official/`，同时把
   `manual.md` 改名为 `manual.txt`。
2. 按上表把外部 `assets/` 与 `romfs/` 资源复制到
   `runtime_mods/accel-axe-official/` 的对应相对路径。
3. 把 `guides/` 的两份指南复制到构建根目录，并各复制一份到
   `runtime_mods/accel-axe-official/`。
4. 把 `tools/` 的两个 Python 文件复制到构建根目录的 `tools/`。

Windows 和 Android/OHOS 都没有编译步骤，使用同一套 Lua 源文件；上述组装可
在任一平台完成。

## 验证 / Verification

在组装好的发布树根目录运行：

```text
python -X utf8 tools/verify_content.py
```

在 POSIX 上可使用 `python3 -X utf8 tools/verify_content.py`。0.14.2 的期望
输出包含：

```text
official schema / windows / reachability: OK
material-free cheat compatibility: scoped real-recipe adapter OK
energy gauge: foreground custom HUD only OK
draggable HUD layout: touch/data adapter OK
Hunter's Notes manual: 6 pages, 50 rows; standalone Markdown/CSV OK
runtime-toggle material-free trade adapter: startup-off watcher OK
```

`export_manual.py` 可以在组装后从 `manual.txt` 重新生成两份独立指南；重新
生成后按上面的步骤把它们复制到运行时目录。验证器和导出器只操作本地文件，
不需要启动游戏。

## 游戏内测试入口 / In-game test entry

1. 将组装好的 `accel-axe-official` 目录放入官方 Relink 根目录的
   `runtime_mods/`，按需要启用（本模组不依赖其他模组）。
2. 用 official MHGUXX-Relink 1.0-preview 与 MHGU 1.4.0 启动测试存档，进入
   一个任务。0.14.2 的启动日志应包含
   `foreground HUD atlas ready`、`controller_v1 registered (foreground HUD)`
   和 `status HUD origin hook installed`。
3. 若测试助战猎人使用爆速斧，还需要 `counter-support-rm` 1.5.0 或更新版本和带可选按角色
   内容控制器/装备目录导出的宿主兼容构建；只加载本模组时验证玩家操作路径。
   助战联合复验记录基于 `accel-axe-official` 0.14.0 与 `counter-support-rm`
   1.5.0，0.14.2 没有重跑联合测试。0.14.2 的收刀挂点修复在隔离 Windows 中
   验证了城镇启动、Bherna → 结云村以及正常拔刀/收刀；安卓实机复测仍待完成。
   物理触屏、Android/OHOS 和默认 16:9 之外的 HUD 锚点没有在 0.14.2 单独验证。

# 构建、安装与验证 / Build, installation and verification

## 环境 / Requirements

- MHGUXX-Relink **1.0-preview**，Runtime Mods API v1，MHGU **1.4.0**。
- 纯 Lua 运行时，无需编译器、SDK、原生库或本机二进制。Windows 与 Android
  使用同一套源码；v2.3.0 随包记录的真机验证平台为 Android aarch64。
- 使用运行时公开接口：`rm.register_controller_v1`、配置读写、HUD 绘制/测量、
  模组数据读写与只读 guest 读取。调整模式的拖动/缩放在宿主提供
  `rm.touch_points`（0.29.0+）时启用；没有该接口的旧宿主退化为仅使用滑条。
- 无 Hook、无 guest 写入、无 Forge 或旧 SDK 依赖，也不占用编号、ROMFS、
  ARC 或动作库资源。

## 源码到运行目录 / Source-to-runtime mapping

| 本目录相对路径 | 运行目录相对路径 |
|---|---|
| `main.lua` | `runtime_mods/fadongjineng-rm/main.lua` |
| `mod.ini` | `runtime_mods/fadongjineng-rm/mod.ini` |
| `lib/skills.lua` | `runtime_mods/fadongjineng-rm/lib/skills.lua` |

这三份文件就是完整的 v2.3.0 运行时 MOD，目录名必须与运行 ID
`fadongjineng-rm` 相同。`mod.ini` 指向 `main.lua`，`main.lua` 通过
`rm.asset_read("lib/skills.lua")` 读取技能名称表；目录层级必须保留。
仓库的 `.gitattributes` 将文本规范为 LF 换行，不改变 Lua 内容。

`source.json`、本说明、`NOTICE.md` 和 `CHANGES.md` 是登记或开发文档，
不需要复制到运行目录。宿主通过 `rm.data_write` 在模组数据目录维护
`hud_pos.bin`，该运行期文件不属于源码或发布包。

## 安装 / Install

1. 在 Relink 根目录建立 `runtime_mods/fadongjineng-rm/`。
2. 按上表复制三份运行时文件（Windows 与 Android 相同），没有生成或编译步骤。
3. 用官方 MHGUXX-Relink 1.0-preview 与 MHGU 1.4.0 启动，在 F1 中启用本模组。
   默认显示 HUD；F1 的位置、字号和调整模式设置由宿主保存。

## 验证 / Verification

仓库静态检查（验证登记、源码格式与报告，不启动游戏）：

```text
python tools/team.py check
python -m unittest discover -s tests
python tools/compat.py --ci --check-report
```

随 v2.3.0 提交包提供的 Android 真机记录：aarch64，2400×1080，内容区
1900×854，MHGUXX-Relink 1.0-preview（versionCode 1500）。记录结果为单指拖动
跟手、双指缩放连续、松手写盘且重启后位置保持、关闭调整模式后触摸不再移动，
滑条与触摸设置可并存。该记录随包提供，本次源码上传未在 Windows 或 Android
上独立重跑；Windows 的 v2.3.0 实机、无 `rm.touch_points` 的旧宿主退化路径、
其他分辨率/输入设备与联机场景仍属未测项。CI 通过只表示登记与源码检查通过，
不等同于运行时兼容性结论。

## 版本与未改动范围 / Version scope

本目录对应 v2.3.0：在 v2.0.0 HUD 基础上增加位置/字号滑条、调整模式开关、
单指拖动、双指缩放、持久化以及城镇 4 行预览。技能表读取、`guest_read_*`
取数和 `build_rows()` 的发动判定保持原样。详细改动见 `CHANGES.md`；原始提交包
的升级 diff 仅作辅助记录，未纳入本次源码登记。

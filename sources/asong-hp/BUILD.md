# 怪物血条 / Monster HP overlay · v1.0-Relink

[使用说明 / User guide](GUIDE.md) · [模块登记 / Manifest](mod.ini) · [源码 / Source](hp.c) · [MIT 许可 / License](LICENSE)

`asong-hp` 是 Akumi-xu 基于 [Asongguo/mhgu-hp-overlay](https://github.com/Asongguo/mhgu-hp-overlay/tree/1f113226aa209484759a0190a51aab06c36c4c4b) 的 Relink 原生移植。保留 The Skyline Project 和 Jeffi 的 MIT 许可及署名。适用于 MHGU 1.4.0、原生 ABI 17 和提供 HUD 接口的宿主。显示名称见 `names.inc`。本项目有独立的运行 ID，不读取旧版 `hp_overlay.ini`。

Akumi-xu adapted [Asongguo/mhgu-hp-overlay](https://github.com/Asongguo/mhgu-hp-overlay/tree/1f113226aa209484759a0190a51aab06c36c4c4b) to native Relink. Retain the MIT license and credits for The Skyline Project and Jeffi. Requires MHGU 1.4.0 and native ABI 17 with HUD support. See `names.inc` for display labels. This module has its own runtime ID and ignores the old `hp_overlay.ini`.

## 从源码构建 / Build from source

Windows 上使用 Python 3.10+。将 `RELINK_CC` 设为 UCRT64 MinGW Clang 路径，`RELINK_SDK` 设为有 `runtime/mod_native.h` 和 `runtime/mod_native_lookup.h` 的 SDK 根目录，`ANDROID_NDK_ROOT` 指向 NDK r27c 的 Windows 版本。在仓库根目录执行，输出目录须为新路径。两端共用 `mod.ini`，输出与源码分开。

On Windows with Python 3.10+, set `RELINK_CC` to UCRT64 MinGW Clang, `RELINK_SDK` to the SDK containing both headers under `runtime/` and `ANDROID_NDK_ROOT` to the Windows NDK r27c root. From the repository root choose a new output directory. Windows x64 and Android ARM64 use the same manifest.

```powershell
python -B sources/asong-hp/build.py ../asong-hp-output
```

正式版已有 Windows 隔离任务记录，覆盖血条变化、百分比和部位显示。Android 仅编译，未验证全部怪物、联机及自定义字体。

Existing Windows quest tests cover changes to HP, percentages and part displays. Android was compiled only. Full monster coverage, multiplayer and custom fonts remain untested.
